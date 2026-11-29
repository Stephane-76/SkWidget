#!/usr/bin/env bash
# Configures and builds third-party/skia for one SkWidget target from the args.gn
# kept in this directory. Skia itself is not part of the repository: clone it
# first (see SKIA_COMMIT below), then
#
#   cmake/skia/buildSkia.sh wasm            # out/canvaskit_wasm, needs $EMSDK
#   cmake/skia/buildSkia.sh Viewer          # out/Viewer, macOS release
#   cmake/skia/buildSkia.sh Debug           # out/Debug, macOS and Windows debug
#   cmake/skia/buildSkia.sh Release         # out/Release, Windows release
#
# Extra arguments are passed to ninja as targets. Without them, wasm builds the
# libraries SkExample links (svg skia) and the native directories build
# everything, which includes the tools (sk_app, window) the Xcode projects link.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
SK_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
SKIA_DIR="${SKIA_DIR:-$SK_ROOT/third-party/skia}"
SKIA_URL="https://skia.googlesource.com/skia.git"
# The commit the SkWidget sources are built against (canvaskit/0.42.0-936-g3a8e3ab993).
SKIA_COMMIT="3a8e3ab9939d532ba50cab7a91d145e767e193dd"

if [ $# -lt 1 ]; then
	echo "usage: $0 wasm|Viewer|Debug|Release [ninja targets...]" >&2
	exit 1
fi
MODE="$1"
shift

case "$MODE" in
	wasm)
		OUT_DIR="canvaskit_wasm"
		DEFAULT_TARGETS="svg skia"
		;;
	Viewer|Debug|Release)
		OUT_DIR="$MODE"
		DEFAULT_TARGETS=""
		;;
	*)
		echo "buildSkia: unknown mode '$MODE' (wasm, Viewer, Debug or Release)" >&2
		exit 1
		;;
esac
ARGS_FILE="$SCRIPT_DIR/$OUT_DIR.args.gn"

if [ ! -d "$SKIA_DIR" ]; then
	echo "buildSkia: $SKIA_DIR not found. Clone Skia first:" >&2
	echo "  git clone $SKIA_URL $SKIA_DIR && git -C $SKIA_DIR checkout $SKIA_COMMIT" >&2
	exit 1
fi
cd "$SKIA_DIR"

CURRENT="$(git rev-parse HEAD 2>/dev/null || echo unknown)"
if [ "$CURRENT" != "$SKIA_COMMIT" ]; then
	echo "buildSkia: warning, Skia is at $CURRENT, SkWidget was built against $SKIA_COMMIT" >&2
fi

# Dependencies (third_party/externals), gn and ninja, the way Skia fetches them.
if [ ! -d third_party/externals/freetype ]; then
	python3 tools/git-sync-deps
fi
if [ ! -x bin/gn ]; then
	python3 bin/fetch-gn
fi
if [ ! -x third_party/ninja/ninja ]; then
	python3 bin/fetch-ninja
fi

mkdir -p "out/$OUT_DIR"
if [ "$MODE" = "wasm" ]; then
	if [ -z "${EMSDK:-}" ] || [ ! -x "$EMSDK/upstream/emscripten/em++" ]; then
		echo "buildSkia: EMSDK must point to an installed Emscripten (em++ not found)" >&2
		exit 1
	fi
	# The args.gn carries the absolute emsdk path: fill it in from the environment.
	sed "s#@EMSDK@#$EMSDK#g" "$ARGS_FILE" > "out/$OUT_DIR/args.gn"
else
	cp "$ARGS_FILE" "out/$OUT_DIR/args.gn"
fi

echo "buildSkia: $MODE -> $SKIA_DIR/out/$OUT_DIR"
bin/gn gen "out/$OUT_DIR"
# shellcheck disable=SC2086
third_party/ninja/ninja -C "out/$OUT_DIR" ${@:-$DEFAULT_TARGETS}
