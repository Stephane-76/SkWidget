#!/usr/bin/env bash
# Build every target for the browser, or one target when a name is passed.
# SK_COMPIL=DEBUG keeps the Sker checks. SK_64Bit=ON selects wasm64 (separate output tree).
set -euo pipefail
cd "$(dirname "$0")"
TARGET="${1:-}"
: "${SK_COMPIL:=RELEASE}"
: "${SK_64Bit:=OFF}"
SK_BUILD_DIR="wasm"
if [ "${SK_64Bit}" = "ON" ] || [ "${SK_64Bit}" = "on" ] || [ "${SK_64Bit}" = "1" ]; then
	SK_BUILD_DIR="wasm64"
fi
if [ -z "${EMSDK:-}" ] || [ ! -f "${EMSDK}/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake" ]; then
	echo "compilWasm: EMSDK must point at an Emscripten SDK" >&2
	exit 1
fi

echo "compilWasm: SK_COMPIL=${SK_COMPIL} SK_64Bit=${SK_64Bit} (${SK_BUILD_DIR})"
cmake -G "Unix Makefiles" -B "build/${SK_BUILD_DIR}" -DSK_PLATFORM=wasm \
	-DCMAKE_BUILD_TYPE=Release \
	-DSK_COMPIL_MODE="${SK_COMPIL}" \
	-DSK_MEMORY64="${SK_64Bit}" \
	-DSK_WASM_OUTPUT_SUBDIR="${SK_BUILD_DIR}" \
	-DCMAKE_TOOLCHAIN_FILE="${EMSDK}/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake"
if [ -n "${TARGET}" ]; then
	cmake --build "build/${SK_BUILD_DIR}" --target "${TARGET}"
else
	cmake --build "build/${SK_BUILD_DIR}"
fi
