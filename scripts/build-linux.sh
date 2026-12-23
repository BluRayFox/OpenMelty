#!/usr/bin/env bash
set -Eeuo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd -- "${SCRIPT_DIR}/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-${PROJECT_ROOT}/build-linux}"
BUILD_TYPE="${BUILD_TYPE:-Release}"
JOBS="${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)}"

if ! command -v cmake >/dev/null 2>&1; then
    echo "Error: cmake is not installed." >&2
    exit 1
fi

echo "==> Configuring OpenMelty for Linux"
cmake -S "${PROJECT_ROOT}" -B "${BUILD_DIR}" \
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}"

echo "==> Building OpenMelty (Linux)"
cmake --build "${BUILD_DIR}" --parallel "${JOBS}"

echo "==> Build complete: ${BUILD_DIR}/OpenMelty"
