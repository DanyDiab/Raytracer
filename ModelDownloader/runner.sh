#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd -- "$SCRIPT_DIR/.." && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"
PROCESSOR="$BUILD_DIR/ModelConverter/ModelProcessor"
MANIFEST="$SCRIPT_DIR/manifest.json"

if ! command -v cmake >/dev/null 2>&1; then
    printf 'Error: cmake is required to build ModelProcessor.\n' >&2
    exit 1
fi

cmake -S "$SCRIPT_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" --target ModelProcessor --parallel 2

"$SCRIPT_DIR/Downloader.sh"
"$PROCESSOR" "$MANIFEST"

printf 'Model download and processing complete. GLB assets are in %s/Models\n' "$PROJECT_ROOT"
