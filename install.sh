#!/usr/bin/env bash
set -euo pipefail

PROJECT_ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
CUDA_TOOLKIT_VERSION="${CUDA_TOOLKIT_VERSION:-12-8}"
CUDA_TOOLKIT_ROOT="/usr/local/cuda-${CUDA_TOOLKIT_VERSION//-/.}"
MINIMUM_CMAKE_VERSION=3.27

if ! command -v apt-get >/dev/null 2>&1; then
    printf 'Error: install.sh currently supports Debian/Ubuntu systems with apt-get.\n' >&2
    exit 1
fi

if (( EUID == 0 )); then
    APT=(apt-get)
    PRIVILEGE=()
else
    if ! command -v sudo >/dev/null 2>&1; then
        printf 'Error: run as root or install sudo to install system packages.\n' >&2
        exit 1
    fi
    APT=(sudo apt-get)
    PRIVILEGE=(sudo)
fi

"${APT[@]}" update
"${APT[@]}" install -y --no-install-recommends \
    build-essential \
    ca-certificates \
    cmake \
    curl \
    git \
    gnupg \
    jq \
    libglm-dev \
    libxcursor-dev \
    libxi-dev \
    libxinerama-dev \
    libx11-dev \
    libxrandr-dev \
    libvulkan-dev \
    pkg-config \
    zlib1g-dev

source /etc/os-release

has_cuda_toolkit_headers() {
    [[ -x "$CUDA_TOOLKIT_ROOT/bin/nvcc" ]] && {
        [[ -f "$CUDA_TOOLKIT_ROOT/include/curand_kernel.h" ]] ||
        [[ -f "$CUDA_TOOLKIT_ROOT/targets/x86_64-linux/include/curand_kernel.h" ]]
    }
}

if ! has_cuda_toolkit_headers || ! command -v ncu >/dev/null 2>&1; then
    case "${ID}:${VERSION_ID}" in
        ubuntu:22.04) CUDA_REPO_DISTRO=ubuntu2204 ;;
        ubuntu:24.04) CUDA_REPO_DISTRO=ubuntu2404 ;;
        debian:12) CUDA_REPO_DISTRO=debian12 ;;
        *)
            printf 'Error: automatic CUDA/Nsight Compute installation is unsupported on %s.\n' \
                "${PRETTY_NAME:-$ID $VERSION_ID}" >&2
            exit 1
            ;;
    esac

    if [[ "$(dpkg --print-architecture)" != amd64 ]]; then
        printf 'Error: automatic CUDA installation currently supports amd64 systems only.\n' >&2
        exit 1
    fi

    CUDA_KEYRING_DEB="$(mktemp --suffix=.deb)"
    trap 'if [[ -n "${CUDA_KEYRING_DEB:-}" ]]; then rm -f "$CUDA_KEYRING_DEB"; fi' EXIT
    curl -fsSL \
        "https://developer.download.nvidia.com/compute/cuda/repos/${CUDA_REPO_DISTRO}/x86_64/cuda-keyring_1.1-1_all.deb" \
        -o "$CUDA_KEYRING_DEB"
    "${PRIVILEGE[@]}" dpkg -i "$CUDA_KEYRING_DEB"
    rm -f "$CUDA_KEYRING_DEB"
    CUDA_KEYRING_DEB=""

    "${APT[@]}" update
    if ! has_cuda_toolkit_headers; then
        # Install only the toolkit; cloud VM images should manage their own NVIDIA driver.
        "${APT[@]}" install -y --no-install-recommends "cuda-toolkit-${CUDA_TOOLKIT_VERSION}"
    fi
    if ! command -v ncu >/dev/null 2>&1; then
        "${APT[@]}" install -y --no-install-recommends nsight-compute
    fi
fi

export PATH="$CUDA_TOOLKIT_ROOT/bin:$PATH"
if ! has_cuda_toolkit_headers; then
    printf 'Error: CUDA Toolkit %s or its CURAND headers are unavailable under %s.\n' \
        "$CUDA_TOOLKIT_VERSION" "$CUDA_TOOLKIT_ROOT" >&2
    exit 1
fi
if ! command -v nvcc >/dev/null 2>&1; then
    printf 'Error: CUDA Toolkit is required, but nvcc is still unavailable on PATH.\n' >&2
    exit 1
fi
if ! command -v ncu >/dev/null 2>&1; then
    printf 'Error: Nsight Compute installation completed, but ncu is still unavailable on PATH.\n' >&2
    exit 1
fi

printf 'Using CUDA compiler: %s\n' "$(command -v nvcc)"
printf 'Using Nsight Compute: %s\n' "$(command -v ncu)"
if ! command -v nvidia-smi >/dev/null 2>&1; then
    printf 'Warning: nvidia-smi was not found; this installer does not install GPU drivers. Ensure the VM image provides a working NVIDIA driver.\n' >&2
elif ! nvidia-smi --query-gpu=name,driver_version --format=csv,noheader; then
    printf 'Warning: the NVIDIA driver is unavailable or no GPU is attached. CUDA builds may fail or the application may not run.\n' >&2
fi

read -r _ _ CMAKE_VERSION < <(cmake --version)
if ! dpkg --compare-versions "$CMAKE_VERSION" ge "$MINIMUM_CMAKE_VERSION"; then
    case "$ID" in
        ubuntu) KITWARE_REPO=ubuntu ;;
        *)
            printf 'Error: CMake %s or newer is required; automatic CMake upgrade is supported on Ubuntu only, not %s.\n' \
                "$MINIMUM_CMAKE_VERSION" "${PRETTY_NAME:-$ID $VERSION_ID}" >&2
            exit 1
            ;;
    esac

    KITWARE_KEYRING=/usr/share/keyrings/kitware-archive-keyring.gpg
    KITWARE_LIST=/etc/apt/sources.list.d/raytracer-kitware.list
    curl -fsSL https://apt.kitware.com/keys/kitware-archive-latest.asc \
        | "${PRIVILEGE[@]}" gpg --dearmor --yes -o "$KITWARE_KEYRING"
    printf 'deb [signed-by=%s] https://apt.kitware.com/%s/ %s main\n' \
        "$KITWARE_KEYRING" "$KITWARE_REPO" "$VERSION_CODENAME" \
        | "${PRIVILEGE[@]}" tee "$KITWARE_LIST" >/dev/null
    "${APT[@]}" update
    "${APT[@]}" install -y --no-install-recommends kitware-archive-keyring cmake
    hash -r
    read -r _ _ CMAKE_VERSION < <(cmake --version)
fi

if ! dpkg --compare-versions "$CMAKE_VERSION" ge "$MINIMUM_CMAKE_VERSION"; then
    printf 'Error: CMake %s or newer is required, but found %s.\n' \
        "$MINIMUM_CMAKE_VERSION" "$CMAKE_VERSION" >&2
    exit 1
fi
printf 'Using CMake %s\n' "$CMAKE_VERSION"

HOST_CXX="$(command -v g++)"
CUDA_COMPILER="$(command -v nvcc)"
CMAKE_CONFIGURE=(cmake --preset release)
if [[ "$(cmake --help)" == *"--fresh"* ]]; then
    CMAKE_CONFIGURE=(cmake --fresh --preset release)
fi

"${CMAKE_CONFIGURE[@]}" \
    "-DCMAKE_CUDA_HOST_COMPILER=$HOST_CXX" \
    "-DCMAKE_CUDA_COMPILER=$CUDA_COMPILER" \
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build --preset release --parallel
bash "$PROJECT_ROOT/ModelDownloader/runner.sh"

printf 'Release build and model download/processing complete.\n'
