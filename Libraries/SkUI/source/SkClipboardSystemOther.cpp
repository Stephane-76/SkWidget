//=============================================================================
// SkClipboardSystemOther.cpp
// Platforms without a system clipboard bridge yet (Linux, browser).
// The clipboard of the application stays inside the process: copy and paste
// work in the application, not with the other applications.
// Left for a platform neither SkClipboardSystemMac.mm nor
// SkClipboardSystemWindows.cpp covers.
//=============================================================================
#if !defined(__APPLE__) && !defined(_WIN32)

#include "SkClipboardSystem.hpp"

namespace SkUI {

	void InstallSystemClipboard() {
		// No bridge: tClipboard keeps its internal behavior.
	}

}

#endif
