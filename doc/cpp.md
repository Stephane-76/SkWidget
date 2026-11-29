# Working with SkWidget in C++

The interface lives in an XML file. Classes and measurements are written in the same file, in the manner of CSS. C++ loads that file, finds widgets by id, and connects their signals. `SkExample` is the working copy of this pattern: `SkExample/source/SkUIMain.cpp` loads the shell, and `SkExample/source/screens/` connects each screen.

Headers are included by name (`#include <SkButton.hpp>`). Linking `SkUI` publishes the include directories of `SkUI`, `SkWord`, `SkFormat`, and `SkRoot`.

## Namespaces and types

| Namespace | What it holds |
| --- | --- |
| `SkUI` | Widgets, the window, screens, signals, the XML factory |
| `SkRoot` | `tString` (UTF-8), `t16String`, `tBool`, `tInt`, `tChar` |
| `SkFormat` | CSS units (`tUnitCss`) and the style compiler |

Application code usually opens with:

```cpp
using namespace SkRoot;
using namespace SkUI;
```

`tUnitCss` is in `SkFormat`. Include `<SkUnitMetrics.hpp>` when a length is built from code.

## Where an application starts

The library creates the window, then calls `MainSkUI`. The application defines that function. It runs once, from `tWindow::onAttach`, with the window already open. A `false` return tells the caller that loading failed. The library leaves the window open, so print the reason before returning.

```cpp
namespace SkUI {

tBool MainSkUI(tWindow* sWindow) {
    tResourceRoot* wResources = sWindow->ResourceRoot();
    // Native: the source tree. Browser: the memory file system the page filled.
    // Shared icons first, then this application's svg/, so a local file wins.
    wResources->Directory(SK_APP_DIR);
    wResources->LoadSvgFrom(SK_SHARED_SVG_DIR);
    wResources->LoadSvg();
    return LoadShell(sWindow);
}

}
```

`SK_APP_DIR` and `SK_SHARED_SVG_DIR` are compile definitions. On the desktop they are filesystem paths. In the browser the page copies the trees to `/YourApp` and `/svg`, and the definitions use those paths. `SkExample/CMakeLists.txt` shows both.

An icon is an SVG file. The key is the file name without `.svg`. `svg-icon="save"` draws `svg/save.svg`. Load the shared `svg/` directory first and the application's `svg/` second: a file with the same name replaces the shared icon.

## The XML the code talks to

A shell file has one `<Window>`. A `<style>` placed directly under it reaches the shell and every screen. Each `<screen id="...">` holds the widgets of one screen, and an optional `<style>` that reaches only that screen. Ids are unique inside one screen. Two screens may reuse `Action`.

```xml
<Window>
    <style><![CDATA[
        :root { --ink: #1A1A1A; }
        .button { color: var(--ink); }
    ]]></style>
    <widget id="Content" class="content" display="client"/>
    <screen id="Home">
        <button id="Save" class="button" text="Save" width="88px" height="32px"/>
    </screen>
</Window>
```

`tWidgetFactory::LoadXml` reads a `<Window>` into the window root, adopts the window size, and lays the tree out. `ReadXml` only adds the children: a screen uses it, and the manager lays the tree out when the screen is shown. `ReadScreen` reads one `<screen>` and returns the text of its `<style>`.

Both readers call `RegisterWidgets()`, which registers the built-in tags. A tag of your own is registered before `LoadXml` (see [A widget of your own](#a-widget-of-your-own)).

Built-in tags:

| XML tag | C++ class |
| --- | --- |
| `widget` | `tWidget` |
| `group` | `tGroup` |
| `label` | `tLabel` |
| `button`, `menuapp` | `tButton`, `tMenuApp` |
| `editor` | `tTextEditor` |
| `check`, `radio`, `switch`, `togglebutton` | `tCheck`, `tRadio`, `tSwitch`, `tToggleButton` |
| `listbox`, `treeview`, `combobox` | `tListBox`, `tTreeView`, `tComboBox` |
| `menu` | `tMenu` |
| `modal`, `popup` | `tModal`, `tPopup` |
| `calendar`, `color_picker`, `clock`, `slider` | `tCalendar`, `tColorPicker`, `tClock`, `tSlider` |
| `tab`, `tabcontrol` | `tTab`, `tTabControl` |
| `splitter` | `tSplitter` |
| `scrollview` (and `scroll_view`) | `tScrollView` |
| `svg` | `tSVG` |
| `fontlistbox`, `fontcombobox` | `tFontListBox`, `tFontComboBox` |

`display` docks a child in its parent: `top`, `bottom`, `left`, `right`, `client`. `layout="flex"` or `layout="grid"` (or `display="flex"` / `display="grid"`) places the children with flex or grid. An empty width or height is auto. `class` is the CSS class (`SubClass` in C++). With no class, the stylesheet matches `InternalClass()`, which is the tag name.

## Finding a widget

From the window, the search starts at the root and walks the attached tree. The shell and the screen currently shown are visible. A hidden screen is not.

```cpp
tButton* wSave = sWindow->FindWidget<tButton>("Save");
tLabel* wStatus = sWindow->FindWidget<tLabel>("Status");
```

The result is null when the id is missing or the widget is another class. Test it before use.

From a screen, `Find` searches that screen only, including while the screen is hidden, once `Load` has run. That is why two screens can both contain `id="Action"`.

```cpp
tButton* wAction = Find<tButton>("Action");
```

A shell id and a screen id should differ when the lookup is done from the window. The walk starts at the root, so the shell widget is found first.

`tWidget::Find` returns the base pointer. The templated helpers cast it.

## Signals

Each event is a `tSignal<...>` member. `Connect` takes a lambda or any `std::function` and returns an id. The id is never 0. `Disconnect` drops that slot. `DisconnectAll` drops every slot. A slot may connect or disconnect during `Emit`.

```cpp
auto wId = wSave->Clicked.Connect([sWindow](tButton*) {
    ShowStatus(sWindow, "Saved");
});
wSave->Clicked.Disconnect(wId);
```

Slots belong to that signal instance. Copying a widget does not copy them. Connect after the widget exists, which for a screen is `onLoad`.

Capture pointers that outlive the slot. Widgets of a screen stay alive while the `tScreenManager` owns the screen, hidden or shown. The window outlives `MainSkUI`. A slot that runs during the destruction of its widget is too late: disconnect in the owner that is destroyed first, or keep the owner alive longer than the widget.

`Key` and `Char` are on every widget. They run on the focused widget, then on its parents, before `onKey` and `onChar`. Set `*sHandled` to consume the event.

```cpp
wEditor->Key.Connect([](tWidget*, skui::Key sKey, skui::InputState sState,
                         skui::ModifierKey, tBool* sHandled) {
    if ((sKey == skui::Key::kEscape) && (sState == skui::InputState::kDown)) {
        *sHandled = true;
    }
});
```

## One screen

`tScreen` reads a subtree and lets the manager attach it to a content widget. Subclass it when the screen has code. A screen with no code is a plain `tScreen`.

```cpp
class tScreenHome : public tScreen {
protected:
    void onLoad() override;
    void onShow() override;
    void onHide() override;
public:
    tScreenHome(const tString& sXmlDir)
        : tScreen("Home", sXmlDir + "/shell.xml", "Home") {}
};
```

The third argument is the `<screen>` id inside the file. Leave it empty when the whole file is the screen.

`onLoad` runs once, after the XML is read and before the screen is shown. Connect the widgets there. `onShow` and `onHide` run each time the manager attaches or detaches the screen. The subtree stays alive between the two, so a field keeps its text.

`Navigate` asks for another screen. The manager listens.

```cpp
void tScreenHome::onLoad() {
    tButton* wGo = Find<tButton>("GoSettings");
    if (wGo == nullptr) {
        return;
    }
    wGo->Clicked.Connect([this](tButton*) {
        Navigate.Emit(this, "Settings");
    });
}
```

### The manager

Build the manager before the screens. It holds the shared CSS variables, so a screen style can use `var()`. Give it the content widget once the shell is loaded. `Add` takes ownership. `Show` loads the screen on first use, detaches the previous one, and lays the new one out.

Delete the manager from `OnClosing`. That callback runs at the start of the window destructor, before the widget tree. An attached screen belongs to the tree. A hidden screen belongs to the manager. Releasing the manager first frees the hidden screens and their signals.

```cpp
tScreenManager* g_Screens = nullptr;

void ReleaseScreens() {
    delete g_Screens;
    g_Screens = nullptr;
}

tBool LoadShell(tWindow* sWindow) {
    g_Screens = new tScreenManager(nullptr);
    sWindow->OnClosing(ReleaseScreens);

    tString wShell = tString(SK_APP_DIR) + "/xml/shell.xml";
    if (!CompileWindowStyle(g_Screens, wShell)) {
        return false;
    }
    if (!tWidgetFactory::LoadXml(sWindow->Root(), wShell)) {
        return false;
    }
    tWidget* wContent = sWindow->FindWidget<tWidget>("Content");
    if (wContent == nullptr) {
        return false;
    }
    g_Screens->Content(wContent);
    g_Screens->Add(new tScreenHome(SK_APP_DIR));
    g_Screens->Add(new tScreen("About", wShell, "About"));
    g_Screens->ScreenChanged.Connect([sWindow](tScreen* sScreen) {
        ShowStatus(sWindow, "Screen: " + sScreen->Id());
    });
    return g_Screens->Show("Home");
}
```

`AddXml(path)` compiles the shared `<style>` of a file and adds a plain `tScreen` for each `<screen>` that is not already registered. A subclass added first, with the same id, is kept.

`CompileWindowStyle` is application code. `ListScreens` returns the shared `<style>` text. Prefix it with `Variables()` and compile it, then `ShareVariables` so later screens see the same custom properties. `SkExample` does this in `CompileFileStyle`. A syntax error comes back from `tLemonFormatInterface::ErrorWithDetail()`, with the line of the user's text.

A `<style>` inside a `<screen>` is compiled by `tScreen::Load` and scoped to that screen. The global rule is read first. The screen rule overlays it. A menu, a popup, and a modal leave the screen tree while they are open, so they are styled by the window sheet.

`LoadCss(path)` compiles a separate CSS file the same way and shares its `--name` properties. Call it before the screens load.

## Reading and writing

`Text` on a label stores the string and does not repaint. Call `InvalidateSelf` after a change the user should see. `Invalidate` marks the widget and what contains it.

```cpp
void ShowStatus(tWindow* sWindow, const tString& sText) {
    tLabel* wStatus = sWindow->FindWidget<tLabel>("Status");
    if (wStatus == nullptr) {
        return;
    }
    wStatus->Text(sText);
    wStatus->InvalidateSelf();
}
```

`Enabled(false)` keeps the hit and ignores the click. A disabled ancestor disables its descendants. `Visible(false)` removes the widget from painting, hit testing, and layout. `Hide` and `Show` are the same switch.

`Window()->Focus(wWidget)` moves the keyboard focus. `IsEnabled` is false when this widget or an ancestor is disabled.

After a child is added, removed, or resized, call `ApplyFormatUp`. The layout climbs to the first ancestor whose size does not depend on its content.

### Button

`Clicked` fires on mouse release inside the button, on Enter, and on a modal's default button. A menu or a popup opens on the press instead.

```cpp
wSave->Clicked.Connect([](tButton* sButton) {
    sButton->Enabled(false);
});
```

A `<menu>` child is the popup menu. `MenuItemActivated` fires for a leaf, including a leaf inside a submenu, so one connection covers the tree. `MenuItems()` returns the root and creates it on first call. `AddItem` on that root builds the menu from code. The item owns the `tVirtualClass*` passed to `AddItem` and deletes it.

```cpp
wButton->MenuItems()->AddItem("PNG", nullptr);
tWindow* wWindow = Window();
wButton->MenuItemActivated.Connect([wWindow](tButton*, tMenuItem* sItem) {
    ShowStatus(wWindow, sItem->Label());
});
```

`tMenuItem` carries a label, an optional icon (`Svg`), and an optional owned object. It has no window of its own: capture one from `onLoad`. `HasMenu` is true when a menu was declared or built.

`svg-icon` is `SvgKey`. `close="ok"` is `CloseAction`: a click closes the enclosing modal with that action.

On macOS, `tMenuApp` fills the application menu. On Linux and in the browser it is drawn like any other menu title. `InstallMacMenuBar` and `InstallWindowsMenuBar` turn a bar of menu buttons into the system menu bar. Choosing an item still emits `MenuItemActivated` on that button.

### Text editor

`tTextEditor::Text` is UTF-16. Convert at the boundary with the rest of the application.

```cpp
#include <SkUtf.hpp>

tString wName = Utf16ToUtf8(wNameField->Text());
wNameField->Text(Utf8ToUtf16("Ada"));
```

`AllowReturn(true)` (`multiline="true"`) keeps Return as a new line. `Wrap(true)` breaks long lines. `AllowTab(true)` inserts a tab. Otherwise Tab moves the focus.

`EditingFinished` fires when a single-line editor takes Enter, and when the editor loses the focus. `CaretMoved` fires when the caret or the selection moves. Bold, italic, underline, strike, face, size, and alignment go through the methods of the same names, or through `WordApi()`.

### Check, switch, radio, toggle

Each exposes `Check()` / `Check(tBool)` and `Changed(sender, checked)`. `Changed` also fires when code sets `Check`.

Radios that share `Name()` under the same parent are one group: checking one clears the others. A checked radio stays checked. In XML the attribute is `name`.

A toggle button stays pressed. Its checked look is the `:active` rule.

### List, tree, combo

Items declared in XML are `<item text="..."/>`. The same lists can be filled from code.

```cpp
wTools->AddItem("Pencil", nullptr);
wTools->ItemChanged.Connect([](tListBox*, tListBoxItem* sItem) {
    // sItem is the new primary row.
});
wTools->ItemActivated.Connect([](tListBox*, tListBoxItem* sItem) {
    // Double-click or Enter.
});
```

`ClearItems` deletes every item and does not emit `ItemChanged`. Call it outside a handler of that list: the item that raised the signal would be deleted while the slot still runs. The same rule holds for `tTreeView::ClearItems` and `RemoveItem`, and for `tComboBox::ClearItems`.

`Multi(true)` turns on Command-click and Shift-click. `SelectionCount` and `SelectionAt` walk the highlight. The primary index is `SelectIndex`.

A tree item may contain other items. `AddItem(label, object, parent)` appends under `parent`, or at the root when `parent` is null. The item starts expanded and owns `object`.

```cpp
tTreeViewItem* wMesh = wScene->AddItem("Mesh");
wScene->AddItem("Body", nullptr, wMesh);
wScene->Multi(true);
```

`ItemChanged` can receive a null item: in a multi tree, a Command-click can empty the highlight. `ItemToggled` fires when the user folds or unfolds a row. `Expand`, `Collapse`, `ExpandAll`, and `CollapseAll` change the same flag and do not emit `ItemToggled`.

`svg="key"` on an `<item>` is `Svg()`. `ItemPaint` runs for each visible row after its background. The rectangle is the row content. When the item has an icon, the label starts after a square of that height: that square is where a slot paints its own image.

A combo shows the selected label and opens a menu. `text` is the placeholder, shown when the selection is `-1`. `select` is the initial index.

```cpp
wCountry->AddItem("France", nullptr);
wCountry->Select(0);
wCountry->SelectionChanged.Connect([](tComboBox*, tInt sIndex, tMenuItem* sItem) {
    if (sItem == nullptr) {
        return; // selection cleared
    }
});
```

`SelectedLabel` is empty when nothing is selected. `IndexOf(label)` returns `-1` when the label is absent.

An inline `<menu>` (one that is not a child of a button) is a `tMenu` in the tree. Connect `ItemActivated`. Submenu leaves are forwarded to the root menu.

### Modal and popup

A `<modal>` stays where it was declared and stays hidden. `Open` moves it under the root, centers it, and makes it the window modal. `Close(action)` puts it back, still alive, so the next `Open` keeps the fields.

```xml
<modal id="Confirm" width="360px" height="180px" escape="cancel" default="ConfirmOk" focus="ConfirmName">
    <button id="ConfirmCancel" text="Cancel" close="cancel"/>
    <button id="ConfirmOk" text="OK" close="ok"/>
</modal>
```

Escape closes with the `escape` action (`"cancel"` when the attribute is omitted, ignored when it is empty). Enter clicks the `default` button. `focus` names the widget focused on open.

`Closing` runs before the modal closes. Return false to keep it open.

```cpp
wModal->Closing([wName](tModal*, const tString& sAction) -> tBool {
    if (tModal::IsOk(sAction) && Utf16ToUtf8(wName->Text()).empty()) {
        return false;
    }
    return true;
});
wModal->Closed.Connect([](tModal*, tString sAction) {
    // The modal is back in the tree, hidden.
});
wOpen->Clicked.Connect([wModal](tButton*) { wModal->Open(); });
```

`IsOk` is true for the action `"ok"`. `Dismiss` closes with the escape action and does not ask `Closing`. The screen manager uses it when the screen that owns the modal is about to hide.

A `<popup>` is a modal anchored under a widget. As a child of a `<button>` it opens on click. `popup="id"` points a button at a popup declared elsewhere. `Open(anchor)` opens it from code. A click outside closes it with the `outside` action. The rest (`close`, `escape`, `Closing`, `Closed`) is the modal.

### Calendar, color, slider, tabs, splitter

`tCalendar::ItemChanged` fires when the highlighted day changes, including from the arrows. `ItemActivated` fires when the user picks a day (mouse release or Enter). `SelectedItem()` is that day, or null on an empty cell. `SetYearMonth` moves the page. `tCalendarItem::Empty()` is true for a padding cell. `Date()` is a `tClassDate`.

`tColorPicker::Changed` fires with an opaque `SkColor` while the pointer moves, and when code calls `Color`. `SkColorGetR`, `SkColorGetG`, and `SkColorGetB` split it.

`tSlider::Position` is in the same unit as `Total`. `Changed` fires when the thumb moves. `Step` is the keyboard increment.

`tTabControl::Select(index)` shows one page. `Changed` fires with the new index. `Tab(index)` is the page. The page title is `tTab::Text`. The header strip is built by the control.

A splitter resizes the previous in-flow sibling, or the widget named by `target`. The drag axis follows that widget's `display` (`left` / `right` move in X, `top` / `bottom` move in Y). `min-width`, `max-width`, `min-height`, and `max-height` bound the drag. `Moved` fires during the drag with the new size in unzoomed pixels.

`tScrollView` scrolls its children. The scrollable size is the far edge of those children. Bars appear on the axis that overflows. A `position:fixed` descendant stays pinned to the viewport.

`tGroup` is a frame that styles its children as one. While the focus or the pointer is inside, children with a `:focus` or `:hover` rule take that rule. The group itself is not focusable.

`tFontComboBox::FontChanged` fires with the family name. `tClock` paints the time and starts its one-second timer once it belongs to a window.

## Building a widget from code

The parent owns its children and deletes them in its destructor. `AddChildren` takes ownership. It returns false when a sibling already has the same id, and in that case the caller still owns the pointer.

`DeleteChildren` detaches the child and does not delete it. The caller owns it again.

```cpp
tUnitCss wAuto;
tUnitCss wWidth(88, tUnitMetrics::pixels);
tUnitCss wHeight(32, tUnitMetrics::pixels);
tButton* wSave = new tButton("Save", tDisplay::Left, wAuto, wAuto, wWidth, wHeight, true);
wSave->SubClass("button");
wSave->Text("Save");
wSave->SvgKey("save");
if (!wToolbar->AddChildren(wSave)) {
    delete wSave;
    return;
}
wSave->Clicked.Connect([](tButton*) { /* ... */ });
wToolbar->ApplyFormatUp();
```

`tDisplay::Client` fills the remaining dock slot. `Left`, `Right`, `Top`, and `Bottom` dock on that edge. Give a docked widget a length on the fixed axis.

`PlaceChild(widget, index)` moves an existing widget to a new parent, at that index among the children. It returns false when the widget is the parent or an ancestor of the parent.

## A widget of your own

Subclass `tWidget`. `InternalClass` returns the tag name, which is also the CSS class when `class` is empty. `ReadXML` reads the common attributes first (`id`, `class`, `display`, `width`, `height`, flex, grid), then the attributes of the new widget.

Register the tag before `LoadXml` or `ReadScreen`. Those functions call `RegisterWidgets()`, which fills the built-in names. A name that is not built in stays registered.

```cpp
class tGauge : public tWidget {
    SkScalar m_Value = 0;
public:
    tString InternalClass() override { return "gauge"; }
    tGauge() : tWidget() {}

    void ReadXML(tXmlNode* sNode) override {
        tWidget::ReadXML(sNode);
        // Attribute() is the raw text, null when the attribute is absent.
        // AttributeString and AttributeBool cover the common cases.
        if (sNode->Attribute("value") != nullptr) {
            m_Value = SkScalar(atof(sNode->Attribute("value")));
        }
    }

    void onPaint(SkCanvas* sCanvas) override {
        tWidget::onPaint(sCanvas);
        // Paint in local coordinates, inside the padding box.
    }
};

tWidgetFactory::RegisterWidget("gauge", []() -> tWidget* {
    return new tGauge();
});
```

Override `onMouseDown`, `onMouseUp`, `onMouseMove`, or `onKey` to handle input. Return true when the event is consumed. `onTimer` runs after `tWindow::AddTimer(widget, duration)`. `ReleaseTimers` drops the timer of this widget and of its descendants. A hidden screen does that on detach.

`Properties`, `PropertyText`, and `SetPropertyText` describe the attributes the inspector edits. Call the base, then `AddProperty` for each new name.

A visitor is the older hook, used by lists, menus, and the color picker for item painting. `tWidget::Visitor` takes ownership and deletes the previous visitor. Application code connects signals. A visitor is for a paint or measurement hook that a signal does not cover.

## Drag and drop

Set `DragSource(true)` on the widget that can be dragged, and `DropTarget(true)` on the widget that can receive it. A press that moves starts the drag. The deepest target under the pointer wins.

`DragPrepare` runs on the source when the drag starts. `DragHover` and `DragLeft` run on the target. `Dropped` runs on the target that accepts the drop. A slot may set `Accepted` on the `tDrag`. False on prepare cancels the drag. False on hover refuses that target.

```cpp
wChip->DragSource(true);
wChip->DragPrepare.Connect([](tWidget* sSource, tDrag* sDrag) {
    sDrag->Kind("chip");
    sDrag->Text(sSource->Id());
    sDrag->Accepted(true);
});
wBoard->DropTarget(true);
wBoard->DragHover.Connect([](tWidget*, tDrag* sDrag) {
    sDrag->Accepted(sDrag->Kind() == "chip");
});
wBoard->Dropped.Connect([](tWidget* sBoard, tDrag* sDrag) {
    // sDrag->DropX() and DropY() are in the target's coordinates.
});
```

`Kind` names the operation. `Text` is a short payload. `Widget` is an existing widget being moved, or null. With no `DragPaint` slot, the window draws `Widget()` under the pointer, or `Text()` in a chip.

## Files

`OpenFileDialog` and `SaveFileDialog` use the system dialog. They work on bytes, because the browser has no path. The callback runs once. On Windows it may run before the function returns. On macOS, Linux, and in the browser it runs later, from the event loop. Keep the captured state alive until then.

```cpp
OpenFileDialog("Open", "xml", [](tBool sOk, const tString& sName, const tString& sContent) {
    if (!sOk) {
        return;
    }
    // sContent is the file, UTF-8 for a text file. sName has no folder.
});
```

The extension is written without the dot. An empty extension offers every file on open, and adds none on save.

## Styles from C++

`tWindow::ReloadStyles` compiles a list of CSS texts, in order, and lays the window out again. A later text wins. On a syntax error the previous good styles come back, and `sError` explains the line and the column. Pass the text, not a path.

`SubClass("warning")` selects `.warning`. `Id` selects `#ThatId`. `:hover`, `:active`, `:focus`, and `:disabled` are the pseudo-classes the widgets already set. `ApplyFormat("hover")` forces one. `TintBackground` paints a color over the stylesheet rule and does not write the rule.

`ScreenScope` is set by `tScreen` on the screen root. Lookup reads the global rule, then the scoped rule. `ChildStyleScope` is the other prefix: every descendant looks up only the prefixed class and id, which is how a host keeps a user design from restyling the host. The widget that carries `ChildStyleScope` is not itself scoped.

## What owns what

| Object | Owner |
| --- | --- |
| Children of a widget | The parent. The destructor deletes them. |
| A screen | The `tScreenManager`, after `Add`. |
| The screen subtree while shown | The content widget. |
| The screen subtree while hidden | The `tScreen`. |
| A `tVirtualClass*` passed to `AddItem` | The item. |
| A visitor set with `Visitor` | The widget. |
| A modal closed with `Close` | The screen that declared it. |
| A modal closed with `tWindow::CloseModal(true)` | The window deletes it later. `CloseModal(false)` leaves it with the caller. |

`OnClosing` is a function pointer, not a lambda. It runs before the tree is deleted. Release there anything that still points into the tree, the screen manager first.
