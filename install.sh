#!/usr/bin/env bash
set -euo pipefail

PROJECT_ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"

if ! command -v apt-get >/dev/null 2>&1; then
    printf 'Error: install.sh currently supports Debian/Ubuntu systems with apt-get.\n' >&2
    exit 1
fi

if (( EUID == 0 )); then
    APT=(apt-get)
else
    if ! command -v sudo >/dev/null 2>&1; then
        printf 'Error: run as root or install sudo to install system packages.\n' >&2
        exit 1
    fi
    APT=(sudo apt-get)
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
    libvulkan-dev \
    nvidia-cuda-toolkit \
    pkg-config \
    zlib1g-dev

if ! command -v nvcc >/dev/null 2>&1; then
    if [[ -x /usr/local/cuda/bin/nvcc ]]; then
        export PATH="/usr/local/cuda/bin:$PATH"
    else
        printf 'Error: CUDA Toolkit (nvcc) is required but was not found. Install a CUDA Toolkit compatible with your GPU driver, then rerun this script.\n' >&2
        exit 1
    fi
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
