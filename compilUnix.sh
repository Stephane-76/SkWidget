#!/usr/bin/env bash
# Build every target for Linux, or one target when a name is passed.
# CMAKE_BUILD_TYPE=Debug ./compilUnix.sh selects the debug Skia tree.
set -euo pipefail
cd "$(dirname "$0")"
TARGET="${1:-}"
: "${CMAKE_BUILD_TYPE:=Release}"

cmake -G "Unix Makefiles" -B build/unix -DSK_PLATFORM=unix -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE}"
if [ -n "${TARGET}" ]; then
	cmake --build build/unix --target "${TARGET}"
else
	cmake --build build/unix
fi
