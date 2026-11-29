/*
* Copyright 2017 Google Inc.
*
* Use of this source code is governed by a BSD-style license that can be
* found in the LICENSE file.
*/

#define _SK_DAWN

#include "../include/SkWindow.hpp"
#include "../include/SkRoot.hpp"
#include "../include/SkCursor.hpp"
#include "../include/SkMouseCursor.hpp"
#include "../include/SkScrollView.hpp"
#include "../include/SkScrollBar.hpp"
#include "../include/SkSlider.hpp"
#include <SkButton.hpp>
#include "../include/SkClipboardSystem.hpp"
#include "../include/SkKeyboardMac.hpp"
#include <SkLemonFormatInterface.hpp>
#include <SkUtf.hpp>

#if defined(__APPLE__)
#include "include/ports/SkFontMgr_mac_ct.h"
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <cmath>
#include <cstdlib>
#include <dlfcn.h>
#include <objc/message.h>
#include <objc/runtime.h>
#elif defined(_WIN32)
#ifndef SK_BUILD_FOR_WIN
#define SK_BUILD_FOR_WIN
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include "include/ports/SkTypeface_win.h"
#endif

#if defined(SK_GANESH) && !defined(__EMSCRIPTEN__)
#include "include/gpu/ganesh/SkSurfaceGanesh.h"
#endif

#include <memory>
// Start Application ==========================================================
Application* Application::Create(int argc, char** argv, void* platformData) {
    Application* wApplication= new SkUI::tWindow(argc, argv, platformData);
    return(wApplication);
}


using namespace SkWord;

#if defined(__APPLE__)
namespace {

// Mission Control owns Control+Left and Control+Right (symbolic hotkeys 79 and 81).
// Those events never reach the editor, so the caret cannot move by word. Control+Shift
// is a different shortcut and does arrive. Suspend the two hotkeys while this app is
// active, and put back whatever the user had configured when it resigns or quits.
constexpr int kSpaceLeftHotKey = 79;
constexpr int kSpaceRightHotKey = 81;

using tSetSymbolicHotKey = void (*)(int, bool);
using tIsSymbolicHotKey = int (*)(int);

tSetSymbolicHotKey gSetSpaceHotKey = nullptr;
tIsSymbolicHotKey gIsSpaceHotKey = nullptr;
bool gSpaceHotKeyReady = false;
bool gSpaceHotKeySaved = false;
bool gSpaceLeftWasEnabled = false;
bool gSpaceRightWasEnabled = false;
bool gSpaceHotKeyWatching = false;
int gSpaceHotKeyObserver = 0;

void ResolveSpaceHotKeys() {
	if (gSpaceHotKeyReady) return;
	gSpaceHotKeyReady = true;
	void* wLib = dlopen("/System/Library/PrivateFrameworks/SkyLight.framework/SkyLight", RTLD_LAZY);
	if (wLib == nullptr) return;
	gSetSpaceHotKey = reinterpret_cast<tSetSymbolicHotKey>(dlsym(wLib, "CGSSetSymbolicHotKeyEnabled"));
	gIsSpaceHotKey = reinterpret_cast<tIsSymbolicHotKey>(dlsym(wLib, "CGSIsSymbolicHotKeyEnabled"));
}

void RestoreSpaceHotKeys() {
	if (!gSpaceHotKeySaved || (gSetSpaceHotKey == nullptr)) return;
	gSetSpaceHotKey(kSpaceLeftHotKey, gSpaceLeftWasEnabled);
	gSetSpaceHotKey(kSpaceRightHotKey, gSpaceRightWasEnabled);
	gSpaceHotKeySaved = false;
}

void SuppressSpaceHotKeys() {
	ResolveSpaceHotKeys();
	if ((gSetSpaceHotKey == nullptr) || (gIsSpaceHotKey == nullptr) || gSpaceHotKeySaved) return;
	gSpaceLeftWasEnabled = gIsSpaceHotKey(kSpaceLeftHotKey) != 0;
	gSpaceRightWasEnabled = gIsSpaceHotKey(kSpaceRightHotKey) != 0;
	gSpaceHotKeySaved = true;
	gSetSpaceHotKey(kSpaceLeftHotKey, false);
	gSetSpaceHotKey(kSpaceRightHotKey, false);
}

void OnAppActiveNote(CFNotificationCenterRef, void*, CFStringRef sName, const void*, CFDictionaryRef) {
	if (sName == nullptr) return;
	if (CFStringCompare(sName, CFSTR("NSApplicationDidResignActiveNotification"), 0) == kCFCompareEqualTo) {
		RestoreSpaceHotKeys();
	} else {
		SuppressSpaceHotKeys();
	}
}

void InstallSpaceHotKeys() {
	if (gSpaceHotKeyWatching) {
		SuppressSpaceHotKeys();
		return;
	}
	gSpaceHotKeyWatching = true;
	std::atexit(RestoreSpaceHotKeys);
	CFNotificationCenterRef wCenter = CFNotificationCenterGetLocalCenter();
	CFNotificationCenterAddObserver(wCenter, &gSpaceHotKeyObserver, OnAppActiveNote,
		CFSTR("NSApplicationDidBecomeActiveNotification"), nullptr,
		CFNotificationSuspensionBehaviorDeliverImmediately);
	CFNotificationCenterAddObserver(wCenter, &gSpaceHotKeyObserver, OnAppActiveNote,
		CFSTR("NSApplicationDidResignActiveNotification"), nullptr,
		CFNotificationSuspensionBehaviorDeliverImmediately);
	SuppressSpaceHotKeys();
}

void RemoveSpaceHotKeys() {
	if (gSpaceHotKeyWatching) {
		CFNotificationCenterRemoveObserver(CFNotificationCenterGetLocalCenter(),
			&gSpaceHotKeyObserver, nullptr, nullptr);
		gSpaceHotKeyWatching = false;
	}
	RestoreSpaceHotKeys();
}

} // namespace
#endif

#if defined(_WIN32)
namespace {

// One mouse notch travels this many pixels. Same distance as tScrollView's wheel step,
// so a precision touchpad detent matches a click wheel.
const SkScalar k_WinWheelStep = 20;

struct tWinWheel {
    WNDPROC m_Previous = nullptr;
    SkUI::tWindow* m_Window = nullptr;
    SkScalar m_DeltaX = 0;
    SkScalar m_DeltaY = 0;
    tBool m_Pixels = false;
    tBool m_Ready = false;
    tBool m_PanTracking = false;
    tBool m_PanActive = false;
    UINT32 m_PanId = 0;
    POINT m_PanOrigin{};
    POINT m_PanLast{};
};

tWinWheel g_WinWheel;

BOOL CALLBACK FindSkiaApp(HWND sHwnd, LPARAM sParam) {
    wchar_t wClass[32];
    if ((GetClassNameW(sHwnd, wClass, 32) > 0) && (wcscmp(wClass, L"SkiaApp") == 0)) {
        *reinterpret_cast<HWND*>(sParam) = sHwnd;
        return FALSE;
    }
    return TRUE;
}

skui::ModifierKey WheelModifiers(WPARAM sWParam) {
    skui::ModifierKey wKey = skui::ModifierKey::kNone;
    WORD wKeys = GET_KEYSTATE_WPARAM(sWParam);
    if ((wKeys & MK_SHIFT) != 0) {
        wKey = static_cast<skui::ModifierKey>(static_cast<int>(wKey) | static_cast<int>(skui::ModifierKey::kShift));
    }
    if ((wKeys & MK_CONTROL) != 0) {
        wKey = static_cast<skui::ModifierKey>(static_cast<int>(wKey) | static_cast<int>(skui::ModifierKey::kControl));
    }
    return wKey;
}

// A finger or pen drag arrives as WM_POINTER*, not as a mouse wheel.
// Past a few pixels it scrolls the scroll view under the contact.
tBool HandlePointer(HWND sHwnd, UINT sMsg, WPARAM sWParam) {
    if ((sMsg != WM_POINTERDOWN) && (sMsg != WM_POINTERUPDATE) && (sMsg != WM_POINTERUP)) {
        return false;
    }
    if (g_WinWheel.m_Window == nullptr) {
        return false;
    }
    UINT32 wId = GET_POINTERID_WPARAM(sWParam);
    POINTER_INFO wInfo;
    if (!GetPointerInfo(wId, &wInfo) || (wInfo.pointerType == PT_MOUSE)) {
        return false;
    }
    POINT wPoint = wInfo.ptPixelLocation;
    ScreenToClient(sHwnd, &wPoint);
    if (sMsg == WM_POINTERDOWN) {
        g_WinWheel.m_PanTracking = true;
        g_WinWheel.m_PanActive = false;
        g_WinWheel.m_PanId = wId;
        g_WinWheel.m_PanOrigin = wPoint;
        g_WinWheel.m_PanLast = wPoint;
        return false;
    }
    if (!g_WinWheel.m_PanTracking || (g_WinWheel.m_PanId != wId)) {
        return false;
    }
    if (sMsg == WM_POINTERUP) {
        tBool wWasPanning = g_WinWheel.m_PanActive;
        g_WinWheel.m_PanTracking = false;
        g_WinWheel.m_PanActive = false;
        if (wWasPanning) {
            g_WinWheel.m_Window->PanPointer(wPoint.x, wPoint.y, 0, 0, false, true);
            return true;
        }
        return false;
    }
    int wTravelX = wPoint.x - g_WinWheel.m_PanOrigin.x;
    int wTravelY = wPoint.y - g_WinWheel.m_PanOrigin.y;
    if (!g_WinWheel.m_PanActive) {
        if ((wTravelX > -8) && (wTravelX < 8) && (wTravelY > -8) && (wTravelY < 8)) {
            return false;
        }
        if (!g_WinWheel.m_Window->PanPointer(g_WinWheel.m_PanOrigin.x, g_WinWheel.m_PanOrigin.y, 0, 0, true, false)) {
            g_WinWheel.m_PanTracking = false;
            return false;
        }
        g_WinWheel.m_PanActive = true;
    }
    SkScalar wDx = SkScalar(g_WinWheel.m_PanLast.x - wPoint.x);
    SkScalar wDy = SkScalar(g_WinWheel.m_PanLast.y - wPoint.y);
    g_WinWheel.m_PanLast = wPoint;
    g_WinWheel.m_Window->PanPointer(wPoint.x, wPoint.y, wDx, wDy, false, false);
    return true;
}

// sk_app turns every WM_MOUSEWHEEL into +1 or -1 and drops WM_MOUSEHWHEEL.
// A precision touchpad sends partial detents on both axes: keep them here and
// deliver them ourselves so the scroll view can treat them as a gesture.
tBool DispatchWindowsMenu(UINT sId);

LRESULT CALLBACK WheelWndProc(HWND sHwnd, UINT sMsg, WPARAM sWParam, LPARAM sLParam) {
    // The border drag is a nested loop: every mouse step is a full layout and a
    // paint. Skip the per-widget bitmaps until the drag ends, same as wasm,
    // which paints straight to the GPU frame.
    if ((g_WinWheel.m_Window != nullptr) && ((sMsg == WM_ENTERSIZEMOVE) || (sMsg == WM_EXITSIZEMOVE))) {
        g_WinWheel.m_Window->LiveResize(sMsg == WM_ENTERSIZEMOVE);
        if (sMsg == WM_EXITSIZEMOVE) {
            SkUI::tWidget* wRoot = g_WinWheel.m_Window->Root();
            if (wRoot != nullptr) {
                wRoot->InvalidateWidthChildren();
            }
        }
    }
    // The class cursor would come back on every mouse message: answer with ours.
    if ((sMsg == WM_SETCURSOR) && SkUI::MouseCursorPlatform::OnSetCursor(LOWORD(sLParam) == HTCLIENT)) {
        return TRUE;
    }
    if (HandlePointer(sHwnd, sMsg, sWParam)) {
        return 0;
    }
    if ((sMsg == WM_TOUCH) && g_WinWheel.m_PanActive) {
        return 0;
    }
    if ((sMsg == WM_COMMAND) && (HIWORD(sWParam) == 0) && DispatchWindowsMenu(LOWORD(sWParam))) {
        return 0;
    }
    if ((sMsg == WM_MOUSEWHEEL) || (sMsg == WM_MOUSEHWHEEL)) {
        short wRaw = GET_WHEEL_DELTA_WPARAM(sWParam);
        tBool wPixels = (wRaw % WHEEL_DELTA) != 0;
        SkScalar wDelta = wPixels ? (SkScalar(wRaw) / SkScalar(WHEEL_DELTA) * k_WinWheelStep)
                                  : ((wRaw > 0) ? 1 : ((wRaw < 0) ? -1 : 0));
        g_WinWheel.m_Pixels = wPixels;
        g_WinWheel.m_Ready = (wDelta != 0);
        if (sMsg == WM_MOUSEHWHEEL) {
            g_WinWheel.m_DeltaX = wDelta;
            g_WinWheel.m_DeltaY = 0;
        } else {
            g_WinWheel.m_DeltaX = 0;
            g_WinWheel.m_DeltaY = wDelta;
        }
        if ((g_WinWheel.m_Window != nullptr) && g_WinWheel.m_Ready) {
            POINT wPoint{ GET_X_LPARAM(sLParam), GET_Y_LPARAM(sLParam) };
            ScreenToClient(sHwnd, &wPoint);
            g_WinWheel.m_Window->onMouseWheel(0, wPoint.x, wPoint.y, WheelModifiers(sWParam));
        }
        return 0;
    }
    return CallWindowProc(g_WinWheel.m_Previous, sHwnd, sMsg, sWParam, sLParam);
}

// One system-menu command, back to the button that owned the XML menu.
struct tWinMenuLeaf {
    SkUI::tButton* m_Button = nullptr;
    SkUI::tMenuItem* m_Item = nullptr;
};

std::vector<tWinMenuLeaf> g_WinMenuLeaves;
std::vector<HBITMAP> g_WinMenuBitmaps;
HMENU g_WinMenuBar = nullptr;

// 32-bit premultiplied bitmap for a menu row. The menu does not copy it.
HBITMAP MenuBitmap(SkUI::tMenuItem* sItem) {
    if ((sItem == nullptr) || sItem->Svg().empty()) {
        return nullptr;
    }
    SkUI::tWindow* wWindow = SkUI::tWindow::Instance();
    if ((wWindow == nullptr) || (wWindow->ResourceRoot() == nullptr)) {
        return nullptr;
    }
    int wSide = GetSystemMetrics(SM_CXSMICON);
    if (wSide < 16) {
        wSide = 16;
    }
    BITMAPINFO wInfo = {};
    wInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    wInfo.bmiHeader.biWidth = wSide;
    wInfo.bmiHeader.biHeight = -wSide;
    wInfo.bmiHeader.biPlanes = 1;
    wInfo.bmiHeader.biBitCount = 32;
    wInfo.bmiHeader.biCompression = BI_RGB;
    void* wBits = nullptr;
    HBITMAP wBitmap = CreateDIBSection(nullptr, &wInfo, DIB_RGB_COLORS, &wBits, nullptr, 0);
    if ((wBitmap == nullptr) || (wBits == nullptr)) {
        return nullptr;
    }
    if (!wWindow->ResourceRoot()->RasterSvg(sItem->Svg(), wSide, wBits, wSide * 4)) {
        DeleteObject(wBitmap);
        return nullptr;
    }
    g_WinMenuBitmaps.push_back(wBitmap);
    return wBitmap;
}

// Puts the item icon in the check column of the row just appended.
void AttachMenuBitmap(HMENU sMenu, SkUI::tMenuItem* sItem) {
    HBITMAP wBitmap = MenuBitmap(sItem);
    if (wBitmap == nullptr) {
        return;
    }
    MENUINFO wMenu = {};
    wMenu.cbSize = sizeof(wMenu);
    wMenu.fMask = MIM_STYLE;
    wMenu.dwStyle = MNS_CHECKORBMP;
    SetMenuInfo(sMenu, &wMenu);
    MENUITEMINFOW wItem = {};
    wItem.cbSize = sizeof(wItem);
    wItem.fMask = MIIM_BITMAP;
    wItem.hbmpItem = wBitmap;
    int wPos = GetMenuItemCount(sMenu) - 1;
    if (wPos >= 0) {
        SetMenuItemInfoW(sMenu, static_cast<UINT>(wPos), TRUE, &wItem);
    }
}

// UTF-8 label as a wide menu string. A missing '&' marks the first letter.
std::wstring MenuWide(const SkRoot::tString& sText) {
    SkRoot::t16String wUtf16 = SkRoot::Utf8ToUtf16(sText);
    std::wstring wWide;
    wWide.reserve(wUtf16.size() + 1);
    for (SkRoot::t16Char wChar : wUtf16) {
        wWide.push_back(static_cast<wchar_t>(wChar));
    }
    if ((wWide.find(L'&') == std::wstring::npos) && !wWide.empty()) {
        wWide.insert(wWide.begin(), L'&');
    }
    return wWide;
}

void AppendSystemItems(HMENU sMenu, SkUI::tButton* sButton, SkUI::tMenuItem* sRoot) {
    if (sRoot == nullptr) {
        return;
    }
    for (tInt wIndex = 0; wIndex < static_cast<tInt>(sRoot->Count()); wIndex++) {
        SkUI::tMenuItem* wItem = sRoot->MenuItem(wIndex);
        if (wItem == nullptr) {
            continue;
        }
        SkRoot::tString wLabel = wItem->Label();
        if (wLabel == "-") {
            AppendMenuW(sMenu, MF_SEPARATOR, 0, nullptr);
            continue;
        }
        if (wItem->Count() > 0) {
            HMENU wSub = CreatePopupMenu();
            AppendSystemItems(wSub, sButton, wItem);
            AppendMenuW(sMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(wSub), MenuWide(wLabel).c_str());
            AttachMenuBitmap(sMenu, wItem);
            continue;
        }
        g_WinMenuLeaves.push_back({ sButton, wItem });
        AppendMenuW(sMenu, MF_STRING, static_cast<UINT>(g_WinMenuLeaves.size()), MenuWide(wLabel).c_str());
        AttachMenuBitmap(sMenu, wItem);
    }
}

// True when this command belonged to the system menu.
tBool DispatchWindowsMenu(UINT sId) {
    if ((sId == 0) || (sId > g_WinMenuLeaves.size())) {
        return false;
    }
    tWinMenuLeaf& wLeaf = g_WinMenuLeaves[sId - 1];
    if ((wLeaf.m_Button == nullptr) || (wLeaf.m_Item == nullptr)) {
        return false;
    }
    wLeaf.m_Button->MenuItemActivated.Emit(wLeaf.m_Button, wLeaf.m_Item);
    return true;
}

void InstallWindowsScroll(SkUI::tWindow* sWindow) {
    HWND wHwnd = nullptr;
    EnumThreadWindows(GetCurrentThreadId(), FindSkiaApp, reinterpret_cast<LPARAM>(&wHwnd));
    if (wHwnd == nullptr) {
        return;
    }
    g_WinWheel.m_Window = sWindow;
    g_WinWheel.m_Previous = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(wHwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(WheelWndProc)));
}

}  // namespace
#endif

namespace SkUI {

#if defined(_WIN32)
    void InstallWindowsMenuBar(tWidget* sBar) {
        if (sBar == nullptr) {
            return;
        }
        HWND wHwnd = nullptr;
        EnumThreadWindows(GetCurrentThreadId(), FindSkiaApp, reinterpret_cast<LPARAM>(&wHwnd));
        if (wHwnd == nullptr) {
            return;
        }
        if (g_WinMenuBar != nullptr) {
            SetMenu(wHwnd, nullptr);
            DestroyMenu(g_WinMenuBar);
            g_WinMenuBar = nullptr;
        }
        for (HBITMAP wBitmap : g_WinMenuBitmaps) {
            DeleteObject(wBitmap);
        }
        g_WinMenuBitmaps.clear();
        HMENU wBar = CreateMenu();
        g_WinMenuLeaves.clear();
        tWidget::tVectorWidget wChildren;
        sBar->RenumOrder(wChildren);
        for (tWidget* wChild : wChildren) {
            tButton* wButton = dynamic_cast<tButton*>(wChild);
            if ((wButton == nullptr) || !wButton->HasMenu()) {
                continue;
            }
            HMENU wMenu = CreatePopupMenu();
            AppendSystemItems(wMenu, wButton, wButton->MenuItems());
            tString wTitle = wButton->Text();
            if (wTitle.empty()) {
                wTitle = "Menu";
            }
            AppendMenuW(wBar, MF_POPUP, reinterpret_cast<UINT_PTR>(wMenu), MenuWide(wTitle).c_str());
        }
        g_WinMenuBar = wBar;
        SetMenu(wHwnd, wBar);
        DrawMenuBar(wHwnd);
    }
#endif

    extern tBool MainSkUI(tWindow* sWindow);

    /* static */tWindow* StaticShareWindow = nullptr;

    tTimer::tTimer(tWidget* sWidget, tDuration sDuration) : tClass(),
        m_Widget(sWidget),
        m_Duration(sDuration) {
        m_Current = std::chrono::system_clock::now();
    }
    tTimer::tTimer(const tTimer& sChrono) : tClass(sChrono) {
        m_Widget = sChrono.m_Widget;
        m_Duration = sChrono.m_Duration;
        m_Current = sChrono.m_Current;
    }

    tTimer::~tTimer() {}

    void tTimer::Clock() {
        tChrono wNow = std::chrono::system_clock::now();
        if ((wNow - m_Current) > m_Duration) {
            // Advance by the period so the average rate stays exact despite a
            // late poll. When far behind, resync: no burst of catch-up ticks.
            m_Current += std::chrono::duration_cast<tChrono::duration>(m_Duration);
            if ((wNow - m_Current) > m_Duration) {
                m_Current = wNow;
            }
            if (m_Widget != nullptr) {
                m_Widget->onTimer();
            }
        }
    }

    tWidget* tTimer::Widget() { return(m_Widget); };

    void tTimer::Duration(tDuration sDuration) { m_Duration = sDuration; }


    extern bool gUseSkVMBlitter;
    extern bool gSkVMAllowJIT;
    extern bool gSkVMJITViaDylib;

    tWindow::tWindow(int argc, char** argv, void* platformData)
#if defined(SK_GL)
        : fBackendType(Window::BackendType::kNativeGL),
#elif defined(SK_VULKAN)
        : fBackendType(Window::BackendType::kVulkan),
#elif defined(SK_DAWN)
        : fBackendType(Window::BackendType::kGraphiteDawnMetal),
#else
        : fBackendType(Window::BackendType::kRaster),
#endif
        m_Root(nullptr),
        m_Application(nullptr),
        m_FormatRoot(nullptr),
        m_Cursor(nullptr),
        m_Focus(nullptr),
        m_FocusBeforeModal(nullptr),
        m_ShiftKey(false),
        m_ControlKey(false),
        m_EatShortcutChar(false),
        m_Capture(nullptr),
        m_Hover(nullptr),
        m_DragPress(nullptr),
        m_DragPressX(0),
        m_DragPressY(0),
        m_DragX(0),
        m_DragY(0),
        m_Dragging(false),
        m_Drag(),
        m_DropTarget(nullptr),
        m_PanScroll(nullptr),
        m_Invalidate(false),
        m_LiveResize(false),
        m_FullInvalidate(false),
        m_InvalidateRect{0,0,0,0},
#if defined(__APPLE__)
        m_Zoom(3),
#else
#if defined(__EMSCRIPTEN__)
        m_Zoom(1),
#else
        m_Zoom(1),
#endif
#endif
        m_BackingScale(0),
        m_Idle(0),
        m_OnClosing(nullptr) {
        SkGraphics::Init();
 
#if defined(__APPLE__)
        m_FontMgr = SkFontMgr_New_CoreText(nullptr);
#elif defined(_WIN32)
        m_FontMgr = SkFontMgr_New_DirectWrite();
#else
        m_FontMgr = SkFontMgr::RefEmpty();
#endif
        
        m_Application = tApplication::Instance();
        m_FormatRoot = tFormatRoot::Instance();
        // Copy and paste with the other applications (plain text only).
        InstallSystemClipboard();

        StaticShareWindow = this;
#if defined(SK_ENABLE_SVG)
        SkGraphics::SetOpenTypeSVGDecoderFactory(SkSVGOpenTypeSVGDecoder::Make);
#endif
        // The browser has no native window: SkWindowWasm.cpp binds the page
        // canvas and drives the callbacks itself. fWindow stays null there.
        fWindow = nullptr;
#if !defined(__EMSCRIPTEN__)
        fWindow = sk_app::Windows::CreateNativeWindow(platformData);
        fWindow->setRequestedDisplayParams(std::make_unique<skwindow::DisplayParams>());
#if defined(_WIN32)
        InstallWindowsScroll(this);
#endif
#endif
        m_Root = new tRoot("Root", tDisplay::Absolute, tUnitCss(0, tUnitMetrics::pixels), tUnitCss(0, tUnitMetrics::pixels), tUnitCss(0, tUnitMetrics::pixels), tUnitCss(0, tUnitMetrics::pixels), false);
        
        m_Cursor = new tCursor();
        m_Cursor->X(tUnitCss(110, tUnitMetrics::pixels).Pixels());
        m_Cursor->Y(tUnitCss(90, tUnitMetrics::pixels).Pixels());
        m_Cursor->Width(tUnitCss(6, tUnitMetrics::pixels).Pixels());
        m_Cursor->Height(tUnitCss(14, tUnitMetrics::pixels).Pixels());

        // Half a second on, half a second off.
        AddTimer(m_Cursor, tDuration(0.5));

        //m_Application->ConsoleLog(" fWindow->pushLayer(this)\n");
        // register callbacks
#if !defined(__EMSCRIPTEN__)
        fWindow->pushLayer(this);
        fWindow->attach(fBackendType);
#endif
    }

    tWindow::~tWindow() {
#if defined(__APPLE__)
        RemoveSpaceHotKeys();
#endif
        if (m_OnClosing != nullptr) {
            void (*wClosing)() = m_OnClosing;
            m_OnClosing = nullptr;
            wClosing();
        }
        for (auto wChrono : m_VectorTimer) {
            delete(wChrono);
        }
        while (!m_StackDeletedModal.empty()) {
            delete(m_StackDeletedModal.top());
            m_StackDeletedModal.pop();
        }
        m_VectorTimer.clear();
        // Take the caret off its editor first. Hiding it during that editor's
        // destruction would leave it with no parent and nobody to delete it.
        if (m_Cursor != nullptr) {
            if (m_Cursor->Parent() != nullptr) {
                m_Cursor->ChangeParent(nullptr);
            }
            delete m_Cursor;
            m_Cursor = nullptr;
        }
        if (m_Root != nullptr) {
            delete m_Root;
            m_Root = nullptr;
        }
        
        DoneFormatRoot();
        tApplication::Instance()->Clear();
        DoneWordFormat();
#if !defined(__EMSCRIPTEN__)
        fWindow->detach();
        delete fWindow;
#endif
    }

    sk_sp<SkFontMgr> tWindow::FontMgr() { return(m_FontMgr); }
    void tWindow::FontMgr(sk_sp<SkFontMgr> sFontMgr) { m_FontMgr=sFontMgr; }


    tWidget* tWindow::Root() { return(m_Root); };

    void tWindow::Capture(tWidget* sCapture) { 
        m_Capture = sCapture;  

#ifdef WIN32
        if (sCapture != nullptr) {
            HWND wHanle=GetActiveWindow();
            SetCapture(wHanle);
        }  else {
            ReleaseCapture();
        }
#endif
    }
    tWidget* tWindow::Capture() { return(m_Capture); }

    tWidget* tWindow::Modal() {
        if (!m_StackModal.empty()) {
            return(m_StackModal).top();
        }
        return(nullptr);
    }

    tBool tWindow::IsChildrenModal(tWidget* sWidget) {
        if (!m_StackModal.empty()) {
            tWidget* wModal = m_StackModal.top();

            while (sWidget != nullptr) {
                if (sWidget == wModal) 
                    return(true);
                sWidget = sWidget->Parent();
            }
        }
        return(false);
    }
    void tWindow::Hover(tWidget* sHover) {
        if (sHover == m_Hover) {
            return;
        }
        tWidget* wOldHover = m_Hover;
        m_Hover = sHover;
        // The hovered widget counts as inside itself: a group hovered on its own
        // padding is "within" too. Ancestors the pointer leaves are told first.
        for (tWidget* wAncestor = wOldHover; wAncestor != nullptr; wAncestor = wAncestor->Parent()) {
            if ((wAncestor != sHover) && !IsAncestor(wAncestor, sHover)) {
                wAncestor->onHoverWithin(false);
            }
        }
        for (tWidget* wAncestor = sHover; wAncestor != nullptr; wAncestor = wAncestor->Parent()) {
            if ((wAncestor != wOldHover) && !IsAncestor(wAncestor, wOldHover)) {
                wAncestor->onHoverWithin(true);
            }
        }
    }
    tWidget* tWindow::Hover() { return(m_Hover); }

    void tWindow::Focus(tWidget* sFocus) {
        if (sFocus == nullptr) {
            m_Focus = sFocus;
            return;
        }
        if (sFocus->Focusable() && sFocus->IsEnabled()) {
            if (m_Focus != sFocus) {
                if (sFocus->Parent() != nullptr) {
                    sFocus->Parent()->TopChildren(sFocus);
                }
                tWidget* wOldFocus = m_Focus;
                // Ancestors the focus leaves are told first, so the old widget
                // and their children return to the right resting style.
                for (tWidget* wAncestor = (wOldFocus != nullptr) ? wOldFocus->Parent() : nullptr; wAncestor != nullptr; wAncestor = wAncestor->Parent()) {
                    if (!IsAncestor(wAncestor, sFocus)) {
                        wAncestor->onFocusWithin(false);
                    }
                }
                if (wOldFocus != nullptr) {
                    wOldFocus->onLoseFocus();
                    wOldFocus->ApplyFormat(wOldFocus->RestingFormat());
                }
                m_Focus = sFocus;
                m_Focus->onGetFocus();

                // :active is the pressed look. A toggle keeps it while checked, so
                // taking the focus does not wipe the latched style. A plain
                // button gets :focus, or its resting style when that rule is absent.
                if (m_Focus->RestingFormat() == "active") {
                    m_Focus->ApplyFormat("active");
                } else if (m_Focus->HasSpeudoClass("focus")) {
                    m_Focus->ApplyFormat("focus");
                } else {
                    m_Focus->ApplyFormat(m_Focus->RestingFormat());
                }
                // Ancestors the focus enters, now that m_Focus carries its own style.
                for (tWidget* wAncestor = sFocus->Parent(); wAncestor != nullptr; wAncestor = wAncestor->Parent()) {
                    if (!IsAncestor(wAncestor, wOldFocus)) {
                        wAncestor->onFocusWithin(true);
                    }
                }
                // Like a browser: the focused widget is scrolled into view, by
                // every scroll view on its path, innermost first.
                for (tWidget* wAncestor = sFocus->Parent(); wAncestor != nullptr; wAncestor = wAncestor->Parent()) {
                    wAncestor->EnsureVisible(sFocus);
                }
            }
        }
    }

    tBool tWindow::IsAncestor(tWidget* sAncestor, tWidget* sWidget) {
        for (tWidget* wParent = (sWidget != nullptr) ? sWidget->Parent() : nullptr; wParent != nullptr; wParent = wParent->Parent()) {
            if (wParent == sAncestor) {
                return(true);
            }
        }
        return(false);
    }
    tWidget* tWindow::Focus() { return(m_Focus); };

    tApplication* tWindow::Application() { return(m_Application); }

    tFormatRoot* tWindow::FormatRoot() { return(m_FormatRoot); }

    tResourceRoot* tWindow::ResourceRoot() { return(&m_ResourceRoot); }

    tBool tWindow::OpenModal(tWidget* sModal) {
        tWidget* wRoot = Root();
        if (wRoot->AddChildren(sModal)) {
            if (m_StackModal.size() == 0) m_FocusBeforeModal = m_Focus;
            m_StackModal.push(sModal);
            sModal->ApplyFormat();

            sModal->InvalidateSelf();
            //Capture(sModal);
            Focus(sModal);
            return(true);
        }
        return(false);
    }

    tBool tWindow::CloseModal(tBool sDelete) {
        if (!m_StackModal.empty()) {
            Capture(nullptr);
            Hover(nullptr);
            tWidget* wModal = m_StackModal.top();
            if (!Root()->DeleteChildren(wModal)) {
                return(false);
            }
            if (sDelete) {
                m_StackDeletedModal.push(wModal);
            }
            m_StackModal.pop();
            

            if (m_StackModal.size() == 0) {
                Focus(m_FocusBeforeModal);
            } else {
                Focus(Modal());
            }
            return(true);
        }
        return(false);
    }

    void tWindow::Zoom(SkScalar sZoom) {
        if (m_Zoom == sZoom) return;
        m_Zoom = sZoom;
        // Lengths were turned into pixels at the previous zoom. Lay the tree out again.
        if (m_Root != nullptr) {
            m_Root->ApplyFormat();
        }
        Invalidate();
    }
    SkScalar tWindow::Zoom() { return(m_Zoom); }

#if defined(__APPLE__)
    // Resize the Cocoa window without touching the Skia window class.
    void SetMacContentSize(int sWidth, int sHeight) {
        using MsgId = id (*)(id, SEL);
        using MsgIdIndex = id (*)(id, SEL, unsigned long);
        using MsgCount = unsigned long (*)(id, SEL);
        using MsgRect = CGRect (*)(id, SEL);
        using MsgSize = void (*)(id, SEL, CGSize);

        id wApp = ((id (*)(Class, SEL))objc_msgSend)(
            objc_getClass("NSApplication"), sel_registerName("sharedApplication"));
        if (wApp == nil) {
            return;
        }
        id wWindows = ((MsgId)objc_msgSend)(wApp, sel_registerName("windows"));
        unsigned long wCount = ((MsgCount)objc_msgSend)(wWindows, sel_registerName("count"));
        if (wCount == 0) {
            return;
        }
        id wWindow = ((MsgIdIndex)objc_msgSend)(wWindows, sel_registerName("objectAtIndex:"), 0);
        id wView = ((MsgId)objc_msgSend)(wWindow, sel_registerName("contentView"));
        CGRect wBounds = ((MsgRect)objc_msgSend)(wView, sel_registerName("bounds"));
        CGFloat wHeight = sHeight > 0 ? sHeight : wBounds.size.height;
        if (fabs(wBounds.size.width - sWidth) < 1.0 && fabs(wBounds.size.height - wHeight) < 1.0) {
            return;
        }
        ((MsgSize)objc_msgSend)(wWindow, sel_registerName("setContentSize:"), CGSizeMake(sWidth, wHeight));
    }

    // NSView drops the click that activates an inactive window. At launch the
    // app is not key yet, so that first click never arrives. A double-click
    // still delivers its second press, which is why only the double-click works.
    static BOOL AcceptFirstMouse(id, SEL, id) {
        return YES;
    }

    void InstallAcceptFirstMouse() {
        using MsgId = id (*)(id, SEL);
        using MsgIdIndex = id (*)(id, SEL, unsigned long);
        using MsgCount = unsigned long (*)(id, SEL);
        id wApp = ((id (*)(Class, SEL))objc_msgSend)(
            objc_getClass("NSApplication"), sel_registerName("sharedApplication"));
        if (wApp == nil) {
            return;
        }
        id wWindows = ((MsgId)objc_msgSend)(wApp, sel_registerName("windows"));
        if (wWindows == nil) {
            return;
        }
        unsigned long wCount = ((MsgCount)objc_msgSend)(wWindows, sel_registerName("count"));
        if (wCount == 0) {
            return;
        }
        id wWindow = ((MsgIdIndex)objc_msgSend)(wWindows, sel_registerName("objectAtIndex:"), 0);
        id wView = ((MsgId)objc_msgSend)(wWindow, sel_registerName("contentView"));
        if (wView == nil) {
            return;
        }
        Class wClass = object_getClass(wView);
        SEL wSel = sel_registerName("acceptsFirstMouse:");
        Method wExisting = class_getInstanceMethod(objc_getClass("NSView"), wSel);
        const char* wTypes = (wExisting == nullptr) ? "B@:@" : method_getTypeEncoding(wExisting);
        class_addMethod(wClass, wSel, (IMP)AcceptFirstMouse, wTypes);
    }
#endif

    void tWindow::ContentSize(tInt sWidth, tInt sHeight) {
#if defined(__APPLE__)
        SetMacContentSize(sWidth, sHeight);
#else
        (void)sWidth;
        (void)sHeight;
#endif
    }

    // next loop on idle launch fWindow->inval();
    void tWindow::Invalidate() {
        m_Invalidate = true;
        m_FullInvalidate = true;
    };

    void tWindow::Invalidate(tWidget* sWidget) {
        m_Invalidate = true;
        // A full paint already covers this widget. Narrowing the clip would drop it.
        if (m_FullInvalidate || (sWidget == nullptr)) {
            return;
        }
        SkRect wRect = sWidget->AbsoluteRect();
        if (m_InvalidateRect.isEmpty()) {
            m_InvalidateRect = wRect;
        } else {
            m_InvalidateRect.join(wRect);
        }
    }

    void tWindow::ResetIdle() { m_Idle=0; }

    void tWindow::LiveResize(tBool sLive) { m_LiveResize = sLive; }
    tBool tWindow::LiveResize() { return(m_LiveResize); }

    // Return Keyboard Shift & Control
    tBool tWindow::ShiftKey() { return(m_ShiftKey); }
    tBool tWindow::ControlKey() { return(m_ControlKey); }


    void tWindow::ShowCursor(tWidget* sParent, SkScalar sX, SkScalar sY, SkScalar sWidth, SkScalar sHeight) {
        if (m_Cursor->ChangeParent(sParent)) {
            m_Cursor->X(sX);
            m_Cursor->Y(sY);
            m_Cursor->Width(sWidth);
            m_Cursor->Height(sHeight);
            tCursor* wCursor = dynamic_cast<tCursor*>(m_Cursor);
            wCursor->Black();
        }
    }

    void tWindow::MoveCursor(SkScalar sX, SkScalar sY, SkScalar sWidth, SkScalar sHeight) {
        m_Cursor->X(sX);
        m_Cursor->Y(sY);
        m_Cursor->Width(sWidth);
        m_Cursor->Height(sHeight);
        tCursor* wCursor = dynamic_cast<tCursor*>(m_Cursor);
        wCursor->Black();
    }

    void tWindow::HideCursor() {
        m_Cursor->ChangeParent(nullptr);
    }

    void tWindow::OnClosing(void (*sClosing)()) {
        m_OnClosing = sClosing;
    }

    void tWindow::updateTitle() {
        if (!fWindow) {
            return;
        }

        SkString title("SKER APPLICATION ->");
        if (Window::BackendType::kRaster == fBackendType) {
            title.append("Raster");
        }
        else {
#if defined(SK_GL)
            title.append("GL");
#elif defined(SK_VULKAN)
            title.append("Vulkan");
#elif defined(SK_DAWN)
            title.append("Dawn");
#else
            title.append("Unknown GPU backend");
#endif
        }

        fWindow->setTitle(title.c_str());
    }

    void tWindow::onBackendCreated() {
        this->updateTitle();
#if !defined(__EMSCRIPTEN__)
        fWindow->show();
        fWindow->inval();
#endif
#if defined(__APPLE__)
        // The click that brings the window forward has to count as a click.
        InstallAcceptFirstMouse();
        // Control+Left/Right must reach the editor instead of switching spaces.
        InstallSpaceHotKeys();
        // Option+( must type "{", not "(".
        InstallMacKeyCharacters();
#endif
    }

    void tWindow::onAttach(Window* window) {
        MainSkUI(this);
     }

    namespace {

        // Windows and Linux have no Command key: Ctrl runs the shortcuts, so the
        // window reports it as Command too (Control stays set). Ctrl+Alt is AltGr
        // on many layouts and types characters, so it is left as it is.
        skui::ModifierKey ShortcutModifiers(skui::ModifierKey sModifierKey) {
#if defined(__APPLE__) || defined(__EMSCRIPTEN__)
            // macOS has Command. The browser host already maps Ctrl (skui-host.js).
            return sModifierKey;
#else
            tInt wBits = static_cast<tInt>(sModifierKey);
            tBool wControl = (wBits & static_cast<tInt>(skui::ModifierKey::kControl)) != 0;
            tBool wAlt = (wBits & static_cast<tInt>(skui::ModifierKey::kOption)) != 0;
            if (wControl && !wAlt) {
                wBits |= static_cast<tInt>(skui::ModifierKey::kCommand);
            }
            return static_cast<skui::ModifierKey>(wBits);
#endif
        }

    }

    bool tWindow::onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) {
        sModifierKey = ShortcutModifiers(sModifierKey);
        ResetIdle();
        tBool wResult = false;
        if (sKey == skui::Key::kShift) {
            switch (sState)
            {
            case skui::InputState::kDown:
                m_ShiftKey = true;
                break;
            case skui::InputState::kUp:
                m_ShiftKey = false;
                break;
            default:
                break;
            }
        }
        if (sKey == skui::Key::kCtrl) {
            switch (sState)
            {
            case skui::InputState::kDown:
                m_ControlKey = true;
                break;
            case skui::InputState::kUp:
                m_ControlKey = false;
                break;
            default:
                break;
            }

        }

        // Command shortcuts on the root run before a focused field. A text editor
        // otherwise keeps Command+Z for its own undo and never bubbles the key.
        if ((m_Root != nullptr) && m_Root->IsEnabled() &&
            ((static_cast<tInt>(sModifierKey) & static_cast<tInt>(skui::ModifierKey::kCommand)) != 0)) {
            tBool wHandled = false;
            m_Root->Key.Emit(m_Root, sKey, sState, sModifierKey, &wHandled);
            if (wHandled) {
                if (sState == skui::InputState::kDown) {
                    m_EatShortcutChar = true;
                }
                return(true);
            }
        }

        // Like a browser keydown: the focused widget first, then its ancestors,
        // so a container (dialog, scroll view) sees the keys its children ignore.
        for (tWidget* wTarget = m_Focus; wTarget != nullptr; wTarget = wTarget->Parent()) {
            if (!wTarget->IsEnabled()) {
                continue;
            }
            tBool wHandled = false;
            wTarget->Key.Emit(wTarget, sKey, sState, sModifierKey, &wHandled);
            if (wHandled) {
                return(true);
            }
            if (wTarget->onKey(sKey, sState, sModifierKey)) {
                return(true);
            }
        }
        // No focused widget: the root still hears shortcuts such as Undo.
        if ((m_Focus == nullptr) && (m_Root != nullptr) && m_Root->IsEnabled()) {
            tBool wHandled = false;
            m_Root->Key.Emit(m_Root, sKey, sState, sModifierKey, &wHandled);
            if (wHandled) {
                return(true);
            }
        }
        if (sState == skui::InputState::kDown) {
            tByte wDirection = 0;
            if (!wResult) {
                switch (sKey)
                {
                case skui::Key::kUp:
                case skui::Key::kLeft: wDirection = -1;
                    break;
                case skui::Key::kDown:
                case skui::Key::kRight: wDirection = 1;
                    break;
                case skui::Key::kTab: wDirection = 1;
                    if (m_ShiftKey) wDirection = -1;
                    break;
                default:
                    break;
                }
            }
            if (m_Focus != nullptr) {
                if (m_Focus != Modal()) {
                    // Document order over the whole tree, so Tab enters and leaves
                    // containers. A popup keeps the focus inside itself.
                    if (wDirection != 0) {
                        tWidget* wScope = (Modal() != nullptr) ? Modal() : Root();
                        tWidget* wNewFocus = wScope->NextFocusInTree(m_Focus, wDirection);
                        if (wNewFocus != nullptr) Focus(wNewFocus);
                    }
                }  else {
                    return(false);
                }
            }
        }
        return(true); 
    }

#if defined(__APPLE__)
    // Left button, from NSEvent.pressedMouseButtons. Skia reports both
    // mouseMoved and mouseDragged as kMove, so this is how a lost mouse-up
    // (release outside the window: Mac has no OS capture) is detected.
    static tBool LeftMouseHeld() {
        Class wEvent = objc_getClass("NSEvent");
        if (wEvent == nullptr) {
            return true;
        }
        SEL wSel = sel_registerName("pressedMouseButtons");
        using tPressed = unsigned long (*)(id, SEL);
        unsigned long wButtons = reinterpret_cast<tPressed>(objc_msgSend)(reinterpret_cast<id>(wEvent), wSel);
        return (wButtons & 1ul) != 0;
    }

    // Skia's sk_app forwards scrollingDeltaY only, so a Magic Mouse or trackpad
    // swipe to the side never reaches the widgets. The NSEvent being dispatched
    // is still NSApp.currentEvent: read both axes from it, and the precise flag
    // (pixel deltas, scaled to the backing store like the mouse coordinates).
    static tBool PlatformScrollDeltas(SkScalar& sDeltaX, SkScalar& sDeltaY, tBool& sPixels, tScrollPhase& sPhase) {
        using tMsgId = id (*)(id, SEL);
        using tMsgDouble = double (*)(id, SEL);
        using tMsgBool = bool (*)(id, SEL);
        using tMsgULong = unsigned long (*)(id, SEL);
        id wApp = ((id (*)(Class, SEL))objc_msgSend)(objc_getClass("NSApplication"), sel_registerName("sharedApplication"));
        if (wApp == nullptr) return false;
        id wEvent = ((tMsgId)objc_msgSend)(wApp, sel_registerName("currentEvent"));
        if (wEvent == nullptr) return false;
        const unsigned long k_ScrollWheel = 22; // NSEventTypeScrollWheel
        if (((tMsgULong)objc_msgSend)(wEvent, sel_registerName("type")) != k_ScrollWheel) return false;
        double wDeltaX = ((tMsgDouble)objc_msgSend)(wEvent, sel_registerName("scrollingDeltaX"));
        double wDeltaY = ((tMsgDouble)objc_msgSend)(wEvent, sel_registerName("scrollingDeltaY"));
        bool wPixels = ((tMsgBool)objc_msgSend)(wEvent, sel_registerName("hasPreciseScrollingDeltas"));
        if (wPixels) {
            double wScale = 1;
            id wWindow = ((tMsgId)objc_msgSend)(wEvent, sel_registerName("window"));
            if (wWindow != nullptr) wScale = ((tMsgDouble)objc_msgSend)(wWindow, sel_registerName("backingScaleFactor"));
            wDeltaX *= wScale;
            wDeltaY *= wScale;
        }
        // NSEventPhase bits: Began 1, Changed 2, Stationary 4, Ended 8, Cancelled 16, MayBegin 32.
        const unsigned long k_Began = 1 | 32;
        const unsigned long k_Changed = 2 | 4;
        const unsigned long k_Ended = 8 | 16;
        unsigned long wMomentum = ((tMsgULong)objc_msgSend)(wEvent, sel_registerName("momentumPhase"));
        unsigned long wPhase = ((tMsgULong)objc_msgSend)(wEvent, sel_registerName("phase"));
        sPhase = tScrollPhase::None;
        if (wMomentum & k_Began) sPhase = tScrollPhase::MomentumBegan;
        else if (wMomentum & k_Changed) sPhase = tScrollPhase::MomentumChanged;
        else if (wMomentum & k_Ended) sPhase = tScrollPhase::MomentumEnded;
        else if (wPhase & k_Began) sPhase = tScrollPhase::Began;
        else if (wPhase & k_Changed) sPhase = tScrollPhase::Changed;
        else if (wPhase & k_Ended) sPhase = tScrollPhase::Ended;
        sDeltaX = SkScalar(wDeltaX);
        sDeltaY = SkScalar(wDeltaY);
        sPixels = wPixels;
        return true;
    }
#elif defined(_WIN32)
    static tBool LeftMouseHeld() { return true; }
    static tBool PlatformScrollDeltas(SkScalar& sDeltaX, SkScalar& sDeltaY, tBool& sPixels, tScrollPhase& sPhase) {
        if (!g_WinWheel.m_Ready) {
            return false;
        }
        sDeltaX = g_WinWheel.m_DeltaX;
        sDeltaY = g_WinWheel.m_DeltaY;
        sPixels = g_WinWheel.m_Pixels;
        // No began/ended from Win32. Changed keeps the pixel path without
        // latching the rubber band on (that holds until an Ended that never comes).
        sPhase = sPixels ? tScrollPhase::Changed : tScrollPhase::None;
        g_WinWheel.m_Ready = false;
        return true;
    }
#elif defined(__EMSCRIPTEN__)
    tWasmInput g_WasmInput;

    // The pointer event carries its buttons: a move with bit 0 clear after a
    // press means the release happened outside the canvas.
    static tBool LeftMouseHeld() { return g_WasmInput.m_LeftHeld; }

    // SkUI_Wheel (SkWindowWasm.cpp) left both axes and the delta mode here.
    static tBool PlatformScrollDeltas(SkScalar& sDeltaX, SkScalar& sDeltaY, tBool& sPixels, tScrollPhase& sPhase) {
        if (!g_WasmInput.m_WheelReady) {
            return false;
        }
        sDeltaX = g_WasmInput.m_WheelDeltaX;
        sDeltaY = g_WasmInput.m_WheelDeltaY;
        sPixels = g_WasmInput.m_WheelPixels;
        // No began/ended from the DOM wheel event, same choice as Win32.
        sPhase = sPixels ? tScrollPhase::Changed : tScrollPhase::None;
        g_WasmInput.m_WheelReady = false;
        return true;
    }
#else
    static tBool LeftMouseHeld() { return true; }
    static tBool PlatformScrollDeltas(SkScalar&, SkScalar&, tBool&, tScrollPhase&) { return false; }
#endif

    // A scroll bar keeps its own gesture. Anything else walks up to a drag source.
    tWidget* tWindow::DragSourceAt(SkScalar sX, SkScalar sY) {
        if (m_Root == nullptr) {
            return nullptr;
        }
        tWidget* wHit = m_Root->WidgetAt(sX, sY);
        if (dynamic_cast<tScrollBar*>(wHit) != nullptr) {
            return nullptr;
        }
        tWidget* wWidget = wHit;
        while (wWidget != nullptr) {
            if (wWidget->DragSource() || !wWidget->DragPrepare.Empty()) {
                return wWidget;
            }
            wWidget = wWidget->Parent();
        }
        return nullptr;
    }

    tWidget* tWindow::DropTargetAt(SkScalar sX, SkScalar sY) {
        if (m_Root == nullptr) {
            return nullptr;
        }
        tWidget* wWidget = m_Root->WidgetAt(sX, sY);
        while (wWidget != nullptr) {
            // A list that is dragged from is also where the row is dropped.
            // A widget dragged by itself is not a target: the drop lands on what is under it.
            if (wWidget == m_Drag.Source()) {
                tBool wAlsoTarget = wWidget->DropTarget() || !wWidget->DragHover.Empty() || !wWidget->Dropped.Empty();
                if (!wAlsoTarget) {
                    wWidget = wWidget->Parent();
                    continue;
                }
            }
            if (wWidget->DropTarget() || !wWidget->DragHover.Empty() || !wWidget->Dropped.Empty()) {
                SkPoint wLocal{ 0, 0 };
                wWidget->PointGlobalToChild(sX, sY, wLocal);
                if (wWidget->onDragOver(m_Drag, wLocal.fX, wLocal.fY)) {
                    return wWidget;
                }
            }
            wWidget = wWidget->Parent();
        }
        return nullptr;
    }

    tBool tWindow::BeginDrag() {
        m_Drag = tDrag();
        m_Drag.Press(m_DragPressX, m_DragPressY);
        m_DragX = m_DragPressX;
        m_DragY = m_DragPressY;
        if ((m_DragPress == nullptr) || !m_DragPress->onDragStart(m_Drag)) {
            m_DragPress = nullptr;
            return false;
        }
        // Release the press outside the widget so a button does not click.
        if (m_Capture != nullptr) {
            m_Capture->MouseEvent(-100000, -100000, skui::InputState::kUp, skui::ModifierKey::kNone);
            m_Capture = nullptr;
        } else if (m_DragPress != nullptr) {
            SkPoint wLocal{ 0, 0 };
            m_DragPress->PointGlobalToChild(m_DragPressX, m_DragPressY, wLocal);
            m_DragPress->MouseEvent(wLocal.fX, wLocal.fY, skui::InputState::kUp, skui::ModifierKey::kNone);
        }
        m_Dragging = true;
        m_DropTarget = nullptr;
        Invalidate();
        return true;
    }

    void tWindow::MoveDrag(SkScalar sX, SkScalar sY) {
        // Every move, so a preview drawn in onDragPaint tracks the pointer.
        m_DragX = sX;
        m_DragY = sY;
        tWidget* wNext = DropTargetAt(sX, sY);
        if (wNext != m_DropTarget) {
            if (m_DropTarget != nullptr) {
                m_DropTarget->onDragLeave(m_Drag);
            }
            m_DropTarget = wNext;
        }
        Invalidate();
    }

    void tWindow::FinishDrag(SkScalar sX, SkScalar sY) {
        tWidget* wTarget = DropTargetAt(sX, sY);
        if ((m_DropTarget != nullptr) && (m_DropTarget != wTarget)) {
            m_DropTarget->onDragLeave(m_Drag);
        }
        if (wTarget != nullptr) {
            SkPoint wLocal{ 0, 0 };
            wTarget->PointGlobalToChild(sX, sY, wLocal);
            wTarget->onDrop(m_Drag, wLocal.fX, wLocal.fY);
        }
        m_Dragging = false;
        m_DragPress = nullptr;
        m_DropTarget = nullptr;
        m_Drag = tDrag();
        Invalidate();
    }

    void tWindow::DetachWidget(tWidget* sWidget) {
        if (sWidget == nullptr) {
            return;
        }
        ForgetDrag(sWidget);
        DeleteTimer(sWidget);
        // True when sNeedle is sWidget or a widget inside it.
        auto wInside = [sWidget](tWidget* sNeedle) -> tBool {
            for (tWidget* wWidget = sNeedle; wWidget != nullptr; wWidget = wWidget->Parent()) {
                if (wWidget == sWidget) {
                    return true;
                }
            }
            return false;
        };
        if (wInside(m_Focus)) {
            m_Focus = nullptr;
        }
        if (wInside(m_Hover)) {
            m_Hover = nullptr;
        }
        if (wInside(m_Capture)) {
            m_Capture = nullptr;
        }
        if (wInside(m_PanScroll)) {
            m_PanScroll = nullptr;
        }
        // The caret belongs to the window. Deleting its editor must not free it.
        if ((m_Cursor != nullptr) && (m_Cursor != sWidget) && wInside(m_Cursor)) {
            HideCursor();
        }
    }

    void tWindow::ForgetDrag(tWidget* sWidget) {
        if (m_DragPress == sWidget) {
            m_DragPress = nullptr;
        }
        if (m_DropTarget == sWidget) {
            m_DropTarget = nullptr;
        }
        if (m_Drag.Source() == sWidget) {
            m_Drag.Source(nullptr);
        }
        if (m_Drag.Widget() == sWidget) {
            m_Drag.Widget(nullptr);
        }
        if (m_Dragging && (m_Drag.Source() == nullptr)) {
            m_Dragging = false;
        }
    }

    void tWindow::PaintDropTarget(SkCanvas* sCanvas) {
        if (!m_Dragging || (m_DropTarget == nullptr) || (sCanvas == nullptr)) {
            return;
        }
        // A target that draws its own mark (a tree row) does not also get this frame.
        if (!m_DropTarget->DropTarget()) {
            return;
        }
        SkRect wRect = m_DropTarget->AbsoluteRect();
        SkPaint wFill;
        wFill.setStyle(SkPaint::kFill_Style);
        wFill.setColor(SkColorSetARGB(48, 26, 115, 232));
        sCanvas->drawRect(wRect, wFill);
        SkPaint wStroke;
        wStroke.setStyle(SkPaint::kStroke_Style);
        wStroke.setStrokeWidth(2);
        wStroke.setColor(SkColorSetARGB(255, 26, 115, 232));
        wStroke.setAntiAlias(true);
        sCanvas->drawRect(wRect, wStroke);
    }

    void tWindow::PaintDrag(SkCanvas* sCanvas) {
        if (!m_Dragging || (m_Drag.Source() == nullptr) || (sCanvas == nullptr)) {
            return;
        }
        m_Drag.Source()->onDragPaint(m_Drag, sCanvas, m_DragX, m_DragY);
    }

    // Deliver mouse-up to the captured widget, then drop it. A press that never
    // received its release would otherwise keep every later event.
    void tWindow::ReleaseStaleCapture(tInt sX, tInt sY, skui::ModifierKey sKey) {
        if (m_Capture == nullptr) {
            return;
        }
        tWidget* wHeld = m_Capture;
        SkPoint sMouse{ 0, 0 };
        wHeld->PointGlobalToChild(SkScalar(sX), SkScalar(sY), sMouse);
        wHeld->MouseEvent(sMouse.fX, sMouse.fY, skui::InputState::kUp, sKey);
        m_Capture = nullptr;
    }

    bool tWindow::onMouse(tInt sX, tInt sY, skui::InputState sState, skui::ModifierKey sKey) {
        ResetIdle();
        tBool m_Result = false;
        // Button is already up, but a widget still holds the gesture.
        if ((sState == skui::InputState::kMove) && (m_Capture != nullptr) && !LeftMouseHeld()) {
            ReleaseStaleCapture(sX, sY, sKey);
        }
        // A new press is hit-tested. It must not land on a leftover capture.
        if ((sState == skui::InputState::kDown) && (m_Capture != nullptr)) {
            ReleaseStaleCapture(sX, sY, sKey);
        }
        // An active drag owns the pointer until the release.
        if (m_Dragging) {
            if (sState == skui::InputState::kMove) {
                MoveDrag(SkScalar(sX), SkScalar(sY));
                UpdateMouseCursor(sX, sY);
                return true;
            }
            if (sState == skui::InputState::kUp) {
                FinishDrag(SkScalar(sX), SkScalar(sY));
                UpdateMouseCursor(sX, sY);
                return true;
            }
        }
        // Remember a drag source on the press. The drag starts after a few pixels.
        if (sState == skui::InputState::kDown) {
            m_DragPress = DragSourceAt(SkScalar(sX), SkScalar(sY));
            m_DragPressX = SkScalar(sX);
            m_DragPressY = SkScalar(sY);
        } else if ((sState == skui::InputState::kMove) && (m_DragPress != nullptr)) {
            SkScalar wDx = SkScalar(sX) - m_DragPressX;
            SkScalar wDy = SkScalar(sY) - m_DragPressY;
            // Skia reports the pointer in backing pixels. 6 bare pixels is about
            // 3 points on Retina, inside a normal click, so the release is taken
            // by a drag and the click never lands. 6 points is the drag slop.
            SkScalar wScale = (m_BackingScale > 0) ? m_BackingScale : SkScalar(2);
            SkScalar wSlop = 6 * wScale;
            if ((wDx * wDx + wDy * wDy) >= wSlop * wSlop) {
                if (BeginDrag()) {
                    MoveDrag(SkScalar(sX), SkScalar(sY));
                    UpdateMouseCursor(sX, sY);
                    return true;
                }
            }
        } else if (sState == skui::InputState::kUp) {
            m_DragPress = nullptr;
        }
        // Dispatch to Modal
        if (Modal() != nullptr) {
            tWidget* wModal = Modal();
            SkPoint sMouse{ 0,0 };
            wModal->PointGlobalToChild(SkScalar(sX), SkScalar(sY), sMouse);
            m_Result = wModal->MouseEvent(sMouse.fX, sMouse.fY, sState, sKey);
            // If not m_Result stop propagation
            if (!m_Result)  return(m_Result);
        }
        // Dispatch to Capture
        if (m_Capture != nullptr) {
            SkPoint sMouse{ 0,0 };
            m_Capture->PointGlobalToChild(SkScalar(sX), SkScalar(sY), sMouse);
            m_Result=m_Capture->MouseEvent(sMouse.fX, sMouse.fY, sState, sKey);
            if (sState == skui::InputState::kUp) {
                m_Capture = nullptr;
            }
        }  else {
            if (m_Root!=nullptr) m_Result = m_Root->DelegateMouseEvent(SkScalar(sX), SkScalar(sY), sState, sKey);
            // The move missed every widget (left the content). Drop :hover here,
            // because no child runs the leave path in that case.
            if (!m_Result && (m_Hover != nullptr)) {
                m_Hover->DropHoverFormat();
                Hover(nullptr);
            }
        }
        UpdateMouseCursor(sX, sY);
        return(m_Result);
    }

    void tWindow::UpdateMouseCursor(tInt sX, tInt sY) {
        tWidget* wOwner = m_Capture;
        if ((wOwner == nullptr) && (m_Root != nullptr)) {
            wOwner = m_Root->WidgetAt(SkScalar(sX), SkScalar(sY));
        }
        // Behind a modal the page is inert: the arrow says so.
        tWidget* wModal = Modal();
        if ((wModal != nullptr) && (wOwner != nullptr) && (wOwner != wModal) && !IsAncestor(wModal, wOwner)) {
            wOwner = nullptr;
        }
        tMouseCursor wCursor = tMouseCursor::Default;
        if (wOwner != nullptr) {
            SkPoint wLocal{ 0, 0 };
            wOwner->PointGlobalToChild(SkScalar(sX), SkScalar(sY), wLocal);
            wCursor = wOwner->CursorAt(wLocal.fX, wLocal.fY);
            // CSS-like inheritance: the nearest ancestor with a shape wins.
            for (tWidget* wAncestor = wOwner->Parent(); (wCursor == tMouseCursor::Default) && (wAncestor != nullptr); wAncestor = wAncestor->Parent()) {
                wCursor = wAncestor->MouseCursor();
            }
        }
        // Forced: AppKit puts the arrow back when the pointer crosses a window
        // border, and no event tells us. The call is cheap.
        MouseCursorPlatform::Apply(wCursor, true);
    }
    tBool tWindow::PanPointer(tInt sX, tInt sY, SkScalar sDx, SkScalar sDy, tBool sBegin, tBool sEnd) {
        if (sBegin) {
            m_PanScroll = nullptr;
            tWidget* wUnder = (m_Root != nullptr) ? m_Root->WidgetAt(SkScalar(sX), SkScalar(sY)) : nullptr;
            while (wUnder != nullptr) {
                if ((dynamic_cast<tScrollBar*>(wUnder) != nullptr) || (dynamic_cast<tSlider*>(wUnder) != nullptr)) {
                    return false;
                }
                m_PanScroll = dynamic_cast<tScrollView*>(wUnder);
                if (m_PanScroll != nullptr) {
                    break;
                }
                wUnder = wUnder->Parent();
            }
            return m_PanScroll != nullptr;
        }
        if (m_PanScroll == nullptr) {
            return false;
        }
        if (sEnd) {
            m_PanScroll->onMouseScroll(0, 0, true, tScrollPhase::Ended, skui::ModifierKey::kNone);
            m_PanScroll = nullptr;
            return true;
        }
        return m_PanScroll->onMouseScroll(sDx, sDy, true, tScrollPhase::Changed, skui::ModifierKey::kNone);
    }

    bool tWindow::onMouseWheel(tFloat sDelta, int sX, int sY, skui::ModifierKey sKey) {
        ResetIdle();
        // Skia gives the vertical delta only. The platform may add the horizontal one.
        SkScalar wDeltaX = 0;
        SkScalar wDeltaY = sDelta;
        tBool wPixels = false;
        tScrollPhase wPhase = tScrollPhase::None;
        PlatformScrollDeltas(wDeltaX, wDeltaY, wPixels, wPhase);
        // A trackpad gesture does not move the cursor, so :hover can be empty or
        // stale. The wheel message carries the pointer position: use that.
        tWidget* wUnder = (m_Root != nullptr) ? m_Root->WidgetAt(SkScalar(sX), SkScalar(sY)) : nullptr;
        if (wUnder == nullptr) {
            wUnder = (m_Hover != nullptr) ? m_Hover : m_Focus;
        }
        // Same rule as the mouse buttons: while a modal is open, only its subtree
        // receives the wheel. Outside, the event is swallowed so the page behind
        // does not scroll under the modal.
        tWidget* wModal = Modal();
        if ((wModal != nullptr) && ((wUnder == nullptr) || ((wUnder != wModal) && !IsAncestor(wModal, wUnder)))) {
            return true;
        }
        // An editor, a list or a menu keeps the wheel only while the pointer is on it.
        // A gesture anywhere else in the scroll box scrolls that box.
        tBool wPointerOnFocus = (m_Focus != nullptr) && ((wUnder == m_Focus) || IsAncestor(m_Focus, wUnder));
        SkScalar wNotch = wPixels ? ((wDeltaY > 0) ? 1 : ((wDeltaY < 0) ? -1 : 0)) : wDeltaY;
        if (wPointerOnFocus && (dynamic_cast<tScrollView*>(m_Focus) == nullptr)) {
            // Pixel travel first (a menu walks several rows). A widget that ignores it
            // still receives one notch below.
            if (wPixels && m_Focus->onMouseScroll(wDeltaX, wDeltaY, true, wPhase, sKey)) {
                return true;
            }
            if ((wNotch != 0) && m_Focus->onMouseWheel(wNotch, sKey)) {
                return true;
            }
        }
        // A phase event carries no delta but tells the scroll view the gesture state.
        if ((wDeltaX == 0) && (wDeltaY == 0) && (wPhase == tScrollPhase::None)) {
            return false;
        }
        tWidget* wFrom = wUnder;
        while (wFrom != nullptr) {
            tScrollView* wScroll = dynamic_cast<tScrollView*>(wFrom);
            if (wScroll != nullptr) {
                return wScroll->onMouseScroll(wDeltaX, wDeltaY, wPixels, wPhase, sKey);
            }
            wFrom = wFrom->Parent();
        }
        return false;
    }
    bool tWindow::onTouch(intptr_t owner, skui::InputState sState, tFloat sX, tFloat sY) { 
        ResetIdle();
        // A finger drag is a gesture. Moves and the release stay on the widget
        // that took the press, the same way a mouse capture does.
        if (m_Capture != nullptr) {
            SkPoint sMouse{ 0, 0 };
            m_Capture->PointGlobalToChild(sX, sY, sMouse);
            tBool wResult = m_Capture->MouseEvent(sMouse.fX, sMouse.fY, sState, skui::ModifierKey::kNone);
            if (sState == skui::InputState::kUp) {
                m_Capture = nullptr;
            }
            return wResult;
        }
        if (m_Root == nullptr) {
            return false;
        }
        return(m_Root->DelegateMouseEvent(sX, sY, sState, skui::ModifierKey::kNone));
    }
    // Platform-detected gesture events
    bool tWindow::onFling(skui::InputState sState) {
        ResetIdle();
        return(false);
    }
    bool tWindow::onPinch(skui::InputState sState, tFloat scale, tFloat sX, tFloat sY) { 
        ResetIdle();
        return(false);
    }
    void tWindow::onUIStateChanged(const SkString& stateName, const SkString& stateValue) { }
    void tWindow::onPrePaint() {}

    void tWindow::onPaint(SkSurface* surface) {
    #ifdef __EMSCRIPTEN__DEBUG
        cout << "SkWindow ->on:paint()" << endl;
    #endif
        if (m_Root == nullptr) {
            return;
        }
        SkCanvas* wBack = surface->getCanvas();
        // The window buffer is cleared black outside whatever we draw, so the
        // picture lives here and is copied whole on every present. A GPU
        // target does not keep the pixels outside a partial clip: the browser
        // on a Mac does the same, so Run's small redraw of a button presents
        // the rest of the interface black. Raster pixels stay put across that clip.
        SkImageInfo wInfo = surface->imageInfo();
        if ((m_Frame == nullptr) || (m_Frame->width() != wInfo.width()) || (m_Frame->height() != wInfo.height())) {
            m_Frame.reset();
            m_Frame = SkSurfaces::Raster(wInfo);
            m_FullInvalidate = true;
        }
        if (m_Frame == nullptr) {
            // Paint the window buffer directly, and cover all of it.
            m_FullInvalidate = true;
            m_InvalidateRect.setEmpty();
        }
        if (m_Invalidate && (m_Frame != nullptr)) {
            SkCanvas* wCanvas = m_Frame->getCanvas();
            SkAutoCanvasRestore as(wCanvas, true);
#if defined(__EMSCRIPTEN__)
            // Run dirties one button. On a Mac the browser drops every pixel
            // outside that clip once material textures fill the GPU, so the
            // rest of the interface comes back black. Repaint the whole window.
            m_FullInvalidate = true;
#endif
            tBool wPartial = !m_FullInvalidate && !m_InvalidateRect.isEmpty();
            if (wPartial) {
                // makeOutset returns a new rect. The old call dropped that result.
                // Whole pixels: a fractional edge lets the clip and the white
                // fill round differently, which leaves a one pixel seam.
                SkRect wClip = SkRect::Make(m_InvalidateRect.makeOutset(10, 10).roundOut());
                wCanvas->clipRect(wClip);
                SkPaint wClear;
                wClear.setBlendMode(SkBlendMode::kSrc);
                wClear.setColor(t_Color::White);
                wCanvas->drawRect(wClip, wClear);
            } else {
                wCanvas->clear(t_Color::White);
            }
            
            // quickReject skips every widget that misses this clip. On Windows,
            m_Root->DelegatePaint(wCanvas);
            PaintDropTarget(wCanvas);
            PaintDrag(wCanvas);
            m_InvalidateRect.setEmpty();
            m_FullInvalidate = false;
            m_Invalidate = false;
        }
        if (m_Frame != nullptr) {
            // flushBuffer can paint again before the next invalidate. Copy the
            // picture either way, or that second present shows the black buffer.
            m_Frame->draw(wBack, 0, 0, SkSamplingOptions(), nullptr);
            return;
        }
        if (!m_Invalidate) {
            return;
        }
        SkAutoCanvasRestore as(wBack, true);
        tBool wPartial = !m_FullInvalidate && !m_InvalidateRect.isEmpty();
        if (wPartial) {
            // Whole pixels, see the raster copy above. On the GPU the fill of a
            // fractional rect reached one column the scissor then excluded for
            // every widget: a white line over the full clip height.
            SkRect wClip = SkRect::Make(m_InvalidateRect.makeOutset(10, 10).roundOut());
            wBack->clipRect(wClip);
            // Same start as the raster copy above: the dirty area is white
            // before the widgets paint over it.
            SkPaint wClear;
            wClear.setBlendMode(SkBlendMode::kSrc);
            wClear.setColor(t_Color::White);
            wBack->drawRect(wClip, wClear);
        } else {
            wBack->clear(t_Color::White);
        }
        m_Root->DelegatePaint(wBack);
        PaintDropTarget(wBack);
        PaintDrag(wBack);
        m_InvalidateRect.setEmpty();
        m_FullInvalidate = false;
        m_Invalidate = false;
    }

    void tWindow::onResize(tInt sWidth, tInt sHeight) {
#if defined(__APPLE__)
        // The window works in backing pixels, so one screen point is 1 pixel on a
        // standard display and 2 on Retina. The default zoom is tuned for Retina:
        // follow the screen the window is on (also called when it changes screen),
        // or the interface is twice too big on a standard display.
        if (fWindow != nullptr) {
            SkScalar wScale = fWindow->scaleFactor();
            if ((wScale > 0) && (wScale != m_BackingScale)) {
                const SkScalar k_ReferenceScale = 2;
                SkScalar wPrevious = (m_BackingScale > 0) ? m_BackingScale : k_ReferenceScale;
                m_BackingScale = wScale;
                // A widget uses the average of its own zoom (1) and the window zoom,
                // so it is (1 + zoom) that has to follow the screen density.
                Zoom((1 + m_Zoom) * wScale / wPrevious - 1);
            }
        }
#endif
        if (m_Root != nullptr) {
            m_Root->onResize(SkScalar(sWidth), SkScalar(sHeight));
            m_Root->Invalidate();
        }
    }

    void tWindow::onIdle() {
#if defined(__EMSCRIPTEN__)
        if (m_Idle<1000) m_Idle++;
#elif defined(_M_X64)
        // Sleep() takes milliseconds. The Unix branch feeds this same counter to
        // usleep(), which takes microseconds. Left uncapped, Windows sleeps for
        // seconds and the next paint or click waits out that pause.
        if (m_Idle<16) m_Idle++;
#else
        if (m_Idle<20000000) m_Idle++;
#endif
// Sleep Processor activity done ==========================================
// The browser paces onIdle with requestAnimationFrame: no sleep there, it
// would only spin the main thread.
#if defined(__EMSCRIPTEN__)
#elif !defined(_M_X64)
        usleep(m_Idle);
#else
        Sleep(m_Idle);
#endif
        // timer ==========================================================
        // onTimer may add or delete timers: walk a copy and skip the ones gone.
        tVectorTimer wTimers = m_VectorTimer;
        for (auto wChrono : wTimers) {
            if (std::find(m_VectorTimer.begin(), m_VectorTimer.end(), wChrono) != m_VectorTimer.end()) {
                wChrono->Clock();
            }
        }
        // Deleted Modal ==================================================
        while (!m_StackDeletedModal.empty()) {
            delete(m_StackDeletedModal.top());
            m_StackDeletedModal.pop();
        }
        // Invalidate Screen ==================================================
        if (m_Invalidate) {
#if defined(__EMSCRIPTEN__)
            WasmRequestPaint();
#else
            fWindow->inval();
#endif
        }
    }

    bool tWindow::onChar(SkUnichar sChar, skui::ModifierKey sModifierKey) {
        sModifierKey = ShortcutModifiers(sModifierKey);
#if defined(__APPLE__)
        // sk_app gives the key without its modifiers: Option+( arrives as "(" and the layout
        // types "{". Command and Control are shortcuts, they keep the plain letter.
        {
            tInt wBits = static_cast<tInt>(sModifierKey);
            tBool wOption = (wBits & static_cast<tInt>(skui::ModifierKey::kOption)) != 0;
            tBool wShortcut = (wBits & (static_cast<tInt>(skui::ModifierKey::kCommand) |
                                        static_cast<tInt>(skui::ModifierKey::kControl))) != 0;
            tInt wTyped = 0;
            if (wOption && !wShortcut && MacTypedCharacter(static_cast<tInt>(sChar), wTyped)) {
                sChar = static_cast<SkUnichar>(wTyped);
            }
        }
#endif
        if (m_EatShortcutChar) {
            m_EatShortcutChar = false;
            return true;
        }
        // The letter follows the keyboard layout (AZERTY Z is not the Z key code).
        if ((m_Root != nullptr) && m_Root->IsEnabled() &&
            ((static_cast<tInt>(sModifierKey) & static_cast<tInt>(skui::ModifierKey::kCommand)) != 0)) {
            tBool wHandled = false;
            m_Root->Char.Emit(m_Root, sChar, sModifierKey, &wHandled);
            if (wHandled) {
                return true;
            }
        }
        if ((m_Focus != nullptr) && m_Focus->IsEnabled()) {
            tBool wHandled = false;
            m_Focus->Char.Emit(m_Focus, sChar, sModifierKey, &wHandled);
            if (!wHandled) {
                m_Focus->onChar(sChar, sModifierKey);
            }
        }
        return true;
    }

    void tWindow::ApplyFormat() {
        m_Root->ApplyFormat();
    }

    namespace {

        // Compiles the texts in order into the format pool. Stops at the first error.
        tBool CompileStyles(const tVectorString& sSources, tString& sError) {
            for (const tString& wSource : sSources) {
                tLemonFormatInterface wCompiler;
                if (!wCompiler.Compil(wSource.c_str())) {
                    sError = wCompiler.ErrorWithDetail();
                    return false;
                }
            }
            return true;
        }

    }

    tBool tWindow::ReloadStyles(const tVectorString& sSources, tString& sError) {
        sError.clear();
        // Every pooled rule is deleted, then every delegate forgets its pointers.
        // Nothing paints between this and the layout at the end.
        m_FormatRoot->Reset();
        tDelegateCss::StylesChanged();
        tBool wOk = CompileStyles(sSources, sError);
        if (wOk) {
            m_StyleSources = sSources;
        } else {
            // A half compiled text must not stay: go back to the last good styles.
            m_FormatRoot->Reset();
            tDelegateCss::StylesChanged();
            tString wIgnored;
            CompileStyles(m_StyleSources, wIgnored);
        }
        if (m_Root != nullptr) {
            ApplyFormat();
            // Widgets keep their painted bitmap until they are invalidated.
            m_Root->InvalidateWidthChildren();
        }
        Invalidate();
        return wOk;
    }


    void tWindow::AddTimer(tWidget* sWidget, tDuration sDuration) {
        for (auto wChrono : m_VectorTimer) {
            if (wChrono->Widget() == sWidget) {
                wChrono->Duration(sDuration);
                return;
            };
        }
        m_VectorTimer.push_back(new tTimer(sWidget, sDuration));
    }

    void tWindow::DeleteTimer(tWidget* sWidget) {
        tVectorTimer::iterator wIterator=m_VectorTimer.end();
        for (wIterator = m_VectorTimer.begin(); wIterator != m_VectorTimer.end(); wIterator++) {
            if ((*wIterator)->Widget() == sWidget) {
                break;
            };
        }
        if (wIterator != m_VectorTimer.end()) {
            tTimer* wTimer = *wIterator;
            m_VectorTimer.erase(wIterator);
            delete(wTimer);
        }
    }


    tWindow* tWindow::Instance() {
        return(StaticShareWindow);
    };

}// End of namespace
