//=============================================================================
// SkMouseCursor.hpp
/**
 * @page SkMouseCursor
 * @par
 * @par Native mouse pointer shapes. sk_app does not expose the pointer, so the
 * shape is set here per platform: NSCursor on macOS, WM_SETCURSOR on Windows,
 * XDefineCursor on X11 and the canvas CSS cursor under Emscripten.
 *
 * A widget declares its shape with MouseCursor() or the XML attribute
 * cursor="ew-resize" (CSS names). tWindow asks the widget under the pointer
 * after each mouse event, walks up to the first ancestor with a shape, and
 * applies it. While a widget holds the capture its shape stays.
 */
//=============================================================================
#ifndef SkMouseCursor_hpp
#define SkMouseCursor_hpp

#include <SkTypes.hpp>

using namespace SkRoot;

namespace SkUI {

	enum class tMouseCursor : tByte {
		Default,    // Inherit from the parent; the root shows the arrow
		Arrow,
		Hand,       // CSS pointer
		Text,       // I-beam
		Wait,
		Crosshair,
		Move,
		ResizeEW,   // Horizontal double arrow, vertical splitter
		ResizeNS,   // Vertical double arrow, horizontal splitter
		ResizeNESW,
		ResizeNWSE,
		NotAllowed,
		None        // Hidden pointer
	};

	// CSS name ("pointer", "text", "ew-resize", "col-resize"...) to shape. Unknown: Default.
	tMouseCursor MouseCursorFromText(const tString& sText);
	// Shape to its CSS name. Default gives "default".
	tString MouseCursorText(tMouseCursor sCursor);

	namespace MouseCursorPlatform {
		// Shows sCursor now. Default is shown as the arrow.
		// sForce reapplies a shape already shown: macOS resets the pointer
		// when it crosses a window border, so the window forces it on every move.
		void Apply(tMouseCursor sCursor, tBool sForce);
		// Shape last given to Apply.
		tMouseCursor Current();
		// Windows only: answer to WM_SETCURSOR in the client area. True when
		// the shape was set and the message must not reach DefWindowProc.
		tBool OnSetCursor(tBool sClientArea);
	}

} // end of namespace SkUI

#endif
