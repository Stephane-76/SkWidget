# C++ style

This page describes the C++ already used in SkWidget, so a new file looks like the ones next to it. It is not a second language. `doc/cpp.md` explains how to load the XML and connect signals. This page is only about how the code is written. The same rules are in [style.yaml](style.yaml), in a form a program can read.

Three files come from Skia and keep Skia's layout and BSD header: `Libraries/SkUI/include/SkWindow.hpp`, `Libraries/SkUI/source/SkWindow.cpp`, and `Libraries/SkUI/source/SkTextEditor.cpp`. Leave them as they are. RapidJSON and RapidXML keep the licenses in `third-party/`.

## Files

A type lives in a pair of files. The header is `include/SkName.hpp`, the implementation is `source/SkName.cpp`. The include guard is the file name with `_hpp`:

```cpp
#ifndef SkButton_hpp
#define SkButton_hpp
```

The `.cpp` includes its own header first, with a relative path, then the other project headers, then the C++ standard headers:

```cpp
#include "../include/SkButton.hpp"
#include "../include/SkModal.hpp"

#include <cstdlib>
#include <string>
```

A header includes what it names. Application code includes by name (`#include <SkButton.hpp>`). That path is set by CMake. See `doc/cpp.md`.

Indentation is a tab.

## Namespaces and base types

| Namespace | What it holds |
| --- | --- |
| `SkRoot` | `tString`, `tBool`, `tInt`, `tChar`, `tClass` |
| `SkFormat` | CSS units and the style compiler |
| `SkUI` | Widgets, the window, screens, signals |
| `SkWord` | The word processor |

A type written for this project starts with `t`: `tWidget`, `tButton`, `tString`, `tBool`. An enumeration is an `enum class` (`tDisplay`, `tPropertyKind`). A new boolean field uses `tBool`. The widget constructors already take `bool sFocusable`; leave that signature as it is.

Headers of the libraries open the namespaces they use:

```cpp
using namespace SkRoot;
using namespace SkFormat;

namespace SkUI {
```

## Names

| Kind | Form | Example |
| --- | --- | --- |
| Type | `t` + PascalCase | `tButton` |
| Member | `m_` + PascalCase | `m_SvgKey` |
| Parameter | `s` + PascalCase | `sSender` |
| Local | `w` + PascalCase | `wKey` |

A method is PascalCase. The getter and the setter share the name: `SvgKey()` reads, `SvgKey(wKey)` writes. A virtual hook that the widget calls at a moment in its life starts with `on`: `onClick`, `onMenuOpen`, `onPopupOpen`.

`InternalClass()` returns the factory tag, the same text passed to `RegisterWidget`. A button returns `"button"`. A new widget does the same, so a designer save writes the tag the factory reads back.

## Classes

`tClass` is the ancestor. A widget derives from `tWidget` or from a widget that already derives from it. Members stay `protected` or `private`. The public section is what a caller uses: constructors, signals, and the methods that change the widget.

Signals are public members. A button emits `Clicked` after the visitor's `onClick`.

An owning pointer is a raw pointer. It is `nullptr` when empty, and the destructor `delete`s it. Do not leave a second owner.

## Comments

Comments are in American English. They say why a line exists, or what a non-obvious value means. The file starts with the banner already used throughout the libraries:

```cpp
//=============================================================================
// SkButton Element Button
//=============================================================================
```

Write the banner for the file you are in. A banner copied from `tWidget` onto another class describes the wrong type.

Doxygen is already used on `tClass` (`@brief`, `@param`). A short `//` comment is enough on a widget member. Both stay in American English.
