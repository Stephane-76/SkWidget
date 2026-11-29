//=============================================================================
// SkClipboardSystem.hpp
// Bridge between tClipboard and the clipboard of the operating system.
// Only the plain text goes through. The Sker payload (JSON, XML) stays in
// the process, see SkClipboard.hpp.
//
// Platforms:
//   macOS    NSPasteboard, NSPasteboardTypeString (SkClipboardSystemMac.mm)
//   Windows  CF_UNICODETEXT, OpenClipboard tried a few times (SkClipboardSystemWindows.cpp)
//   others   not written yet. The clipboard stays inside the process
//            (SkClipboardSystemOther.cpp). Next: Linux (X11, Wayland),
//            browser (JavaScript, a user gesture is needed, so the page
//            hands the text to the module).
//=============================================================================
#ifndef SkClipboardSystem_hpp
#define SkClipboardSystem_hpp

#include "SkTypes.hpp"

using namespace SkRoot;

namespace SkUI {

	/// @brief Connect the clipboard of the application to the system clipboard.
	///        Does nothing on a platform without a bridge. Safe to call twice.
	void InstallSystemClipboard();

}

#endif
