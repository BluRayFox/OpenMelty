#!/usr/bin/env bash
set -Eeuo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd -- "${SCRIPT_DIR}/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-${PROJECT_ROOT}/build-psp}"
JOBS="${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)}"

if ! command -v psp-cmake >/dev/null 2>&1; then
    echo "Error: psp-cmake was not found. Install and source the PSPDEV environment first." >&2
    echo "Expected PSPDEV toolchain command: psp-cmake" >&2
    exit 1
fi

echo "==> Configuring OpenMelty for PSP"
psp-cmake -S "${PROJECT_ROOT}" -B "${BUILD_DIR}" -DPSP=ON

echo "==> Building OpenMelty (PSP)"
cmake --build "${BUILD_DIR}" --parallel "${JOBS}"

echo "==> Build complete. EBOOT.PBP should be in: ${BUILD_DIR}"
