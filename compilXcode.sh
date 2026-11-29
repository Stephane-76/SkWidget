#!/usr/bin/env bash
# Build every target for Apple, or one target when a name is passed (SkUI, SkExample, ...).
set -euo pipefail
cd "$(dirname "$0")"
TARGET="${1:-}"

cmake -G Xcode -B build/xcode -DSK_PLATFORM=xcode
if [ -n "${TARGET}" ]; then
	cmake --build build/xcode --config Release --target "${TARGET}"
	cmake --build build/xcode --config Debug --target "${TARGET}"
else
	cmake --build build/xcode --config Release
	cmake --build build/xcode --config Debug
fi
