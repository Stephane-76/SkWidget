# SkWidget

SkWidget draws the whole interface with Skia, instead of wrapping each operating system's controls. A button, a tree, a menu, or a page looks and behaves the same way on macOS, Windows, Linux, and in the browser.

The interface is an XML file, with classes and measurements in the manner of CSS. `SkDesigner` edits that file visually: widgets are placed, their properties are set, the styles are written, and the application reloads the same XML. `SkExample` shows what the library already covers: screens, panes resized by splitters, lists, menus, and a word processor built on SkWord, with fonts, bold, underline, and alignment.

Icons are shared SVG files, and actions go through signals. The same C++ code produces the desktop application and the WebAssembly module.

How to load that file from C++, find a widget, and connect its signals is described in [doc/cpp.md](doc/cpp.md).

![SkExample Home](doc/skexample.jpg)

`SkDesigner` is an optional editor for that file. Widgets, properties, and styles can be changed on the page, or written directly in the XML.

![SkDesigner](doc/skdesigner-app.jpg)

The style sheet is CSS inside the same XML. A `<style>` under the window reaches every screen; a `<style>` inside a screen reaches only that screen. Rules select a widget by its id or its class, and `:root` variables are read back with `var()`. `:hover`, `:active`, `:focus`, and `:disabled` change color, background, and the cursor. A child keeps what it inherits and replaces only the properties it sets: colors, type, padding, position, opacity. `SkDesigner` edits this sheet and shows it in the Styles panel. Skia paints the result, so the same rules apply on every platform.

## Skia

Skia is not in the repository. The CMake files look for it in `third-party/skia`, at commit
`3a8e3ab9939d532ba50cab7a91d145e767e193dd`. The `args.gn` files live in `cmake/skia/`, and
`cmake/skia/buildSkia.sh` applies them. The script also fetches the dependencies, `gn`, and `ninja`.

```bash
git clone https://skia.googlesource.com/skia.git third-party/skia
git -C third-party/skia checkout 3a8e3ab9939d532ba50cab7a91d145e767e193dd
cmake/skia/buildSkia.sh Viewer     # macOS, optimized libraries (out/Viewer)
cmake/skia/buildSkia.sh Debug      # macOS and Windows, debug (out/Debug)
cmake/skia/buildSkia.sh Release    # Windows, optimized (out/Release)
cmake/skia/buildSkia.sh wasm       # browser (out/canvaskit_wasm), with $EMSDK set
```

An official `out/Release` build does not contain the window tools. On macOS the optimized
configuration is `out/Viewer`. The wasm build requires `skia_use_expat = true` and
`skia_use_system_expat = false` (already set in `cmake/skia/canvaskit_wasm.args.gn`), and the
same Emscripten as the libraries (`$EMSDK`).

RapidJSON and RapidXml are shipped in `third-party/`.

## SVG

Shared icons live in `svg/` at the repository root. Each application loads that directory,
then its own `svg/`. A local file with the same name replaces the shared icon.

In the browser, the page copies `svg/` to `/svg`, and the application directory
to `/SkExample` or `/SkDesigner`.

## Build

Build Skia first (see above). One command builds the four libraries and both applications.
Each platform has its own `build/` directory and its own invocation, because the compiler
is chosen at configure time.

```bash
./compilXcode.sh          # Apple,   output in xcode/bin
./compilUnix.sh           # Linux,   output in unix/bin
compilWindows.cmd         # Windows, output in windows/bin
./compilWasm.sh           # browser, output in wasm/bin  ($EMSDK set)
```

A target name limits the build: `./compilXcode.sh SkExample`. The scripts under
`Libraries/` and under the applications call the same command.
