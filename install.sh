#!/usr/bin/env bash
set -euo pipefail

PROJECT_ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
CUDA_TOOLKIT_VERSION="${CUDA_TOOLKIT_VERSION:-12-8}"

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
    cmake \
    curl \
    git \
    jq \
    libglm-dev \
    libxcursor-dev \
    libxi-dev \
    libxinerama-dev \
    libx11-dev \
    libxrandr-dev \
    pkg-config \
    zlib1g-dev

if ! command -v nvcc >/dev/null 2>&1 && [[ -x /usr/local/cuda/bin/nvcc ]]; then
    export PATH="/usr/local/cuda/bin:$PATH"
fi

if ! command -v nvcc >/dev/null 2>&1; then
    # Install only the toolkit; cloud VM images should manage their own NVIDIA driver.
    source /etc/os-release
    case "${ID}:${VERSION_ID}" in
        ubuntu:22.04) CUDA_REPO_DISTRO=ubuntu2204 ;;
        ubuntu:24.04) CUDA_REPO_DISTRO=ubuntu2404 ;;
        debian:12) CUDA_REPO_DISTRO=debian12 ;;
        *)
            printf 'Error: automatic CUDA installation is unsupported on %s %s. Install CUDA Toolkit %s manually, then rerun this script.\n' \
                "${PRETTY_NAME:-$ID}" "$VERSION_ID" "$CUDA_TOOLKIT_VERSION" >&2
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
    "${APT[@]}" install -y --no-install-recommends "cuda-toolkit-${CUDA_TOOLKIT_VERSION}"
    export PATH="/usr/local/cuda-${CUDA_TOOLKIT_VERSION//-/.}/bin:/usr/local/cuda/bin:$PATH"
fi

if ! command -v nvcc >/dev/null 2>&1; then
    printf 'Error: CUDA Toolkit installation completed, but nvcc is still unavailable on PATH.\n' >&2
    exit 1
fi

printf 'Using CUDA compiler: %s\n' "$(command -v nvcc)"
if ! command -v nvidia-smi >/dev/null 2>&1; then
    printf 'Warning: nvidia-smi was not found; this installer does not install GPU drivers. Ensure the VM image provides a working NVIDIA driver.\n' >&2
elif ! nvidia-smi --query-gpu=name,driver_version --format=csv,noheader; then
    printf 'Warning: the NVIDIA driver is unavailable or no GPU is attached. CUDA builds may fail or the application may not run.\n' >&2
fi

HOST_CXX="$(command -v g++)"
CMAKE_CONFIGURE=(cmake --preset release)
if [[ "$(cmake --help)" == *"--fresh"* ]]; then
    CMAKE_CONFIGURE=(cmake --fresh --preset release)
fi

"${CMAKE_CONFIGURE[@]}" "-DCMAKE_CUDA_HOST_COMPILER=$HOST_CXX"
cmake --build --preset release --parallel
bash "$PROJECT_ROOT/ModelDownloader/runner.sh"

printf 'Release build and model download/processing complete.\n'
