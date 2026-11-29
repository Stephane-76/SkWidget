//=============================================================================
// SkMouseCursor.cpp
/**
 * @page SkMouseCursor
 * @par
 * @par Native mouse pointer shapes, one back-end per platform. See SkMouseCursor.hpp.
 */
//=============================================================================

#include "../include/SkMouseCursor.hpp"

#if defined(__APPLE__)
#include <objc/message.h>
#include <objc/runtime.h>
#elif defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__EMSCRIPTEN__)
#include <emscripten.h>
#elif defined(__unix__)
#include <X11/Xlib.h>
#include <X11/cursorfont.h>
#endif

namespace SkUI {

	// CSS names ==============================================================
	namespace {
		struct tCursorName { tMouseCursor m_Cursor; const tChar* m_Name; };
		// First name of a shape is the one MouseCursorText gives back.
		const tCursorName k_CursorNames[] = {
			{ tMouseCursor::Default,    "default" },
			{ tMouseCursor::Default,    "auto" },
			{ tMouseCursor::Default,    "inherit" },
			{ tMouseCursor::Arrow,      "arrow" },
			{ tMouseCursor::Hand,       "pointer" },
			{ tMouseCursor::Hand,       "hand" },
			{ tMouseCursor::Text,       "text" },
			{ tMouseCursor::Wait,       "wait" },
			{ tMouseCursor::Wait,       "progress" },
			{ tMouseCursor::Crosshair,  "crosshair" },
			{ tMouseCursor::Move,       "move" },
			{ tMouseCursor::Move,       "grab" },
			{ tMouseCursor::Move,       "all-scroll" },
			{ tMouseCursor::ResizeEW,   "ew-resize" },
			{ tMouseCursor::ResizeEW,   "col-resize" },
			{ tMouseCursor::ResizeEW,   "e-resize" },
			{ tMouseCursor::ResizeEW,   "w-resize" },
			{ tMouseCursor::ResizeNS,   "ns-resize" },
			{ tMouseCursor::ResizeNS,   "row-resize" },
			{ tMouseCursor::ResizeNS,   "n-resize" },
			{ tMouseCursor::ResizeNS,   "s-resize" },
			{ tMouseCursor::ResizeNESW, "nesw-resize" },
			{ tMouseCursor::ResizeNESW, "ne-resize" },
			{ tMouseCursor::ResizeNESW, "sw-resize" },
			{ tMouseCursor::ResizeNWSE, "nwse-resize" },
			{ tMouseCursor::ResizeNWSE, "nw-resize" },
			{ tMouseCursor::ResizeNWSE, "se-resize" },
			{ tMouseCursor::NotAllowed, "not-allowed" },
			{ tMouseCursor::NotAllowed, "no-drop" },
			{ tMouseCursor::None,       "none" },
		};
	}

	tMouseCursor MouseCursorFromText(const tString& sText) {
		for (const tCursorName& wName : k_CursorNames) {
			if (sText == wName.m_Name) {
				return(wName.m_Cursor);
			}
		}
		return(tMouseCursor::Default);
	}

	tString MouseCursorText(tMouseCursor sCursor) {
		for (const tCursorName& wName : k_CursorNames) {
			if (sCursor == wName.m_Cursor) {
				return(wName.m_Name);
			}
		}
		return("default");
	}

	namespace MouseCursorPlatform {

	namespace {
		tMouseCursor g_Current = tMouseCursor::Default;
		[[maybe_unused]] tBool g_Hidden = false;
	}

	tMouseCursor Current() { return(g_Current); }

// macOS ======================================================================
// NSCursor through the Objective-C runtime: no .mm file, the library stays C++.
#if defined(__APPLE__)

	namespace {
		using tMsgId = id (*)(id, SEL);
		using tMsgVoid = void (*)(id, SEL);
		using tMsgBool = BOOL (*)(id, SEL, SEL);

		id CursorClass() { return(reinterpret_cast<id>(objc_getClass("NSCursor"))); }

		// The class method sName, or nullptr when this macOS lacks it.
		id NamedCursor(const char* sName) {
			id wClass = CursorClass();
			SEL wSelector = sel_registerName(sName);
			if (!reinterpret_cast<tMsgBool>(objc_msgSend)(wClass, sel_registerName("respondsToSelector:"), wSelector)) {
				return(nullptr);
			}
			return(reinterpret_cast<tMsgId>(objc_msgSend)(wClass, wSelector));
		}

		id NativeCursor(tMouseCursor sCursor) {
			id wCursor = nullptr;
			switch (sCursor) {
			case tMouseCursor::Hand:       wCursor = NamedCursor("pointingHandCursor"); break;
			case tMouseCursor::Text:       wCursor = NamedCursor("IBeamCursor"); break;
			case tMouseCursor::Crosshair:  wCursor = NamedCursor("crosshairCursor"); break;
			case tMouseCursor::Move:       wCursor = NamedCursor("openHandCursor"); break;
			case tMouseCursor::ResizeEW:   wCursor = NamedCursor("resizeLeftRightCursor"); break;
			case tMouseCursor::ResizeNS:   wCursor = NamedCursor("resizeUpDownCursor"); break;
			// No public diagonal cursors: these are the ones AppKit uses on window edges.
			case tMouseCursor::ResizeNESW: wCursor = NamedCursor("_windowResizeNorthEastSouthWestCursor"); break;
			case tMouseCursor::ResizeNWSE: wCursor = NamedCursor("_windowResizeNorthWestSouthEastCursor"); break;
			case tMouseCursor::NotAllowed: wCursor = NamedCursor("operationNotAllowedCursor"); break;
			// The system shows the busy pointer itself; the arrow is the closest.
			case tMouseCursor::Wait:
			case tMouseCursor::Default:
			case tMouseCursor::Arrow:
			case tMouseCursor::None:
			default: break;
			}
			if (wCursor == nullptr) {
				wCursor = NamedCursor("arrowCursor");
			}
			return(wCursor);
		}

		void HideNative(tBool sHide) {
			if (sHide == g_Hidden) {
				return;
			}
			reinterpret_cast<tMsgVoid>(objc_msgSend)(CursorClass(), sel_registerName(sHide ? "hide" : "unhide"));
			g_Hidden = sHide;
		}
	}

	void Apply(tMouseCursor sCursor, tBool sForce) {
		if (!sForce && (sCursor == g_Current)) {
			return;
		}
		g_Current = sCursor;
		HideNative(sCursor == tMouseCursor::None);
		id wCursor = NativeCursor(sCursor);
		if (wCursor != nullptr) {
			reinterpret_cast<tMsgVoid>(objc_msgSend)(wCursor, sel_registerName("set"));
		}
	}

	tBool OnSetCursor(tBool) { return(false); }

// Windows ====================================================================
// The window class cursor comes back on every WM_SETCURSOR, so the shape is
// kept here and set from the message handler; Apply alone would flicker.
#elif defined(_WIN32)

	namespace {
		HCURSOR NativeCursor(tMouseCursor sCursor) {
			// IDC_* follows the project character set. SkUI is MultiByte, so
			// these are MAKEINTRESOURCEA and LoadCursorW will not accept them.
			LPCTSTR wName = IDC_ARROW;
			switch (sCursor) {
			case tMouseCursor::Hand:       wName = IDC_HAND; break;
			case tMouseCursor::Text:       wName = IDC_IBEAM; break;
			case tMouseCursor::Wait:       wName = IDC_WAIT; break;
			case tMouseCursor::Crosshair:  wName = IDC_CROSS; break;
			case tMouseCursor::Move:       wName = IDC_SIZEALL; break;
			case tMouseCursor::ResizeEW:   wName = IDC_SIZEWE; break;
			case tMouseCursor::ResizeNS:   wName = IDC_SIZENS; break;
			case tMouseCursor::ResizeNESW: wName = IDC_SIZENESW; break;
			case tMouseCursor::ResizeNWSE: wName = IDC_SIZENWSE; break;
			case tMouseCursor::NotAllowed: wName = IDC_NO; break;
			case tMouseCursor::None:       return(nullptr);
			case tMouseCursor::Default:
			case tMouseCursor::Arrow:
			default: break;
			}
			return(LoadCursor(nullptr, wName));
		}
	}

	void Apply(tMouseCursor sCursor, tBool sForce) {
		if (!sForce && (sCursor == g_Current)) {
			return;
		}
		g_Current = sCursor;
		// Immediate feedback; WM_SETCURSOR keeps it on the next mouse message.
		SetCursor(NativeCursor(sCursor));
	}

	tBool OnSetCursor(tBool sClientArea) {
		// The frame and the borders keep the shapes DefWindowProc gives them.
		if (!sClientArea) {
			return(false);
		}
		SetCursor(NativeCursor(g_Current));
		return(true);
	}

// Emscripten =================================================================
// The browser owns the pointer: the CSS cursor of the canvas does the job.
#elif defined(__EMSCRIPTEN__)

	void Apply(tMouseCursor sCursor, tBool sForce) {
		if (!sForce && (sCursor == g_Current)) {
			return;
		}
		g_Current = sCursor;
		tString wName = MouseCursorText(sCursor);
		EM_ASM({
			var wTarget = (typeof Module !== 'undefined' && Module['canvas']) ? Module['canvas'] : document.body;
			wTarget.style.cursor = UTF8ToString($0);
		}, wName.c_str());
	}

	tBool OnSetCursor(tBool) { return(false); }

// X11 ========================================================================
// sk_app keeps its Display and Window private. A second connection and the
// window under the pointer are enough: the shape is only set while the
// pointer is inside our window. Needs -lX11, which sk_app already links.
#elif defined(__unix__)

	namespace {
		Display* g_Display = nullptr;
		Cursor g_Blank = 0;
		Cursor g_Cursors[16] = { 0 };

		Display* OpenDisplay() {
			if (g_Display == nullptr) {
				g_Display = XOpenDisplay(nullptr);
			}
			return(g_Display);
		}

		Cursor BlankCursor(Display* sDisplay) {
			if (g_Blank != 0) {
				return(g_Blank);
			}
			static char wNoData[] = { 0, 0, 0, 0, 0, 0, 0, 0 };
			XColor wBlack{};
			Pixmap wPixmap = XCreateBitmapFromData(sDisplay, DefaultRootWindow(sDisplay), wNoData, 8, 8);
			g_Blank = XCreatePixmapCursor(sDisplay, wPixmap, wPixmap, &wBlack, &wBlack, 0, 0);
			XFreePixmap(sDisplay, wPixmap);
			return(g_Blank);
		}

		Cursor NativeCursor(Display* sDisplay, tMouseCursor sCursor) {
			if (sCursor == tMouseCursor::None) {
				return(BlankCursor(sDisplay));
			}
			unsigned int wShape = XC_left_ptr;
			switch (sCursor) {
			case tMouseCursor::Hand:       wShape = XC_hand2; break;
			case tMouseCursor::Text:       wShape = XC_xterm; break;
			case tMouseCursor::Wait:       wShape = XC_watch; break;
			case tMouseCursor::Crosshair:  wShape = XC_crosshair; break;
			case tMouseCursor::Move:       wShape = XC_fleur; break;
			case tMouseCursor::ResizeEW:   wShape = XC_sb_h_double_arrow; break;
			case tMouseCursor::ResizeNS:   wShape = XC_sb_v_double_arrow; break;
			case tMouseCursor::ResizeNESW: wShape = XC_bottom_left_corner; break;
			case tMouseCursor::ResizeNWSE: wShape = XC_bottom_right_corner; break;
			case tMouseCursor::NotAllowed: wShape = XC_X_cursor; break;
			default: break;
			}
			tSize wIndex = tSize(sCursor);
			if (g_Cursors[wIndex] == 0) {
				g_Cursors[wIndex] = XCreateFontCursor(sDisplay, wShape);
			}
			return(g_Cursors[wIndex]);
		}

		// Innermost window under the pointer: the client window of our frame.
		Window WindowUnderPointer(Display* sDisplay) {
			Window wRoot = DefaultRootWindow(sDisplay);
			Window wWindow = wRoot;
			for (;;) {
				Window wRootReturn = 0;
				Window wChild = 0;
				int wRootX = 0, wRootY = 0, wWinX = 0, wWinY = 0;
				unsigned int wMask = 0;
				if (!XQueryPointer(sDisplay, wWindow, &wRootReturn, &wChild, &wRootX, &wRootY, &wWinX, &wWinY, &wMask)) {
					return(0);
				}
				if (wChild == 0) {
					return(wWindow == wRoot ? 0 : wWindow);
				}
				wWindow = wChild;
			}
		}
	}

	void Apply(tMouseCursor sCursor, tBool sForce) {
		if (!sForce && (sCursor == g_Current)) {
			return;
		}
		g_Current = sCursor;
		Display* wDisplay = OpenDisplay();
		if (wDisplay == nullptr) {
			return;
		}
		Window wWindow = WindowUnderPointer(wDisplay);
		if (wWindow == 0) {
			return;
		}
		XDefineCursor(wDisplay, wWindow, NativeCursor(wDisplay, sCursor));
		XFlush(wDisplay);
	}

	tBool OnSetCursor(tBool) { return(false); }

// Other ======================================================================
#else

	void Apply(tMouseCursor sCursor, tBool) { g_Current = sCursor; }
	tBool OnSetCursor(tBool) { return(false); }

#endif

	} // namespace MouseCursorPlatform

} // end of namespace SkUI
