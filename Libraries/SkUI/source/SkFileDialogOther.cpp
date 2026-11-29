//=============================================================================
// SkFileDialogOther.cpp
// Platforms without a file dialog yet. The caller sees a cancelled dialog.
// Left for a platform none of SkFileDialogMac.mm, SkFileDialogWasm.cpp,
// SkFileDialogWindows.cpp and SkFileDialogUnix.cpp covers.
//=============================================================================
#if !defined(__APPLE__) && !defined(__EMSCRIPTEN__) && !defined(_WIN32) && !defined(__unix__)

#include "SkFileDialog.hpp"
#include "SkApplication.hpp"

namespace SkUI {

	void OpenFileDialog(const tString& /*sTitle*/, const tString& /*sExtension*/, tOnFileOpened sDone) {
		tApplication::ConsoleError("SkFileDialog: no open dialog on this platform yet\n");
		if (sDone) {
			sDone(false, tString(), tString());
		}
	}

	void SaveFileDialog(const tString& /*sTitle*/, const tString& /*sName*/, const tString& /*sExtension*/, const tString& /*sContent*/, tOnFileSaved sDone) {
		tApplication::ConsoleError("SkFileDialog: no save dialog on this platform yet\n");
		if (sDone) {
			sDone(false, tString());
		}
	}

}

#endif
