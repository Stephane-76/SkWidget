//=============================================================================
// SkFileDialog.hpp
// Open and save a text file with the dialog of the system.
//
// The dialogs work on content, not on paths. A browser gives bytes and no
// path, so this is the one shape that fits every platform. Each function
// calls sDone once. It may be called before the function returns (Windows)
// or later (macOS, browser). Do not rely on either.
//
// Platforms:
//   macOS    NSOpenPanel and NSSavePanel (SkFileDialogMac.mm)
//   browser  input type=file, then showSaveFilePicker or a download
//            (SkFileDialogWasm.cpp). sDone is always called later, from the
//            event loop.
//   Windows  IFileOpenDialog and IFileSaveDialog (SkFileDialogWindows.cpp)
//   Unix     the desktop portal over D-Bus (GIO), then zenity or kdialog
//            (SkFileDialogUnix.cpp). sDone is called later, from the idle
//            loop of the window.
//   others   not written yet. sDone is called with sOk false.
//=============================================================================
#ifndef SkFileDialog_hpp
#define SkFileDialog_hpp

#include "SkTypes.hpp"

#include <functional>

using namespace SkRoot;

namespace SkUI {

	/// @brief Called once when an open dialog ends.
	/// @param[in] sOk false when the user cancelled or the file could not be read
	/// @param[in] sName file name without its folder
	/// @param[in] sContent the bytes of the file, UTF-8 for a text file
	typedef std::function<void(tBool sOk, const tString& sName, const tString& sContent)> tOnFileOpened;

	/// @brief Called once when a save dialog ends.
	/// @param[in] sOk false when the user cancelled or the file could not be written
	/// @param[in] sName file name without its folder, as the user chose it
	typedef std::function<void(tBool sOk, const tString& sName)> tOnFileSaved;

	/// @brief Ask the user for a file and read it.
	/// @param[in] sTitle message shown in the dialog
	/// @param[in] sExtension the only extension offered, without the dot ("xml"). Empty offers all.
	/// @param[in] sDone result
	void OpenFileDialog(const tString& sTitle, const tString& sExtension, tOnFileOpened sDone);

	/// @brief Ask the user where to write sContent.
	/// @param[in] sTitle message shown in the dialog
	/// @param[in] sName file name proposed to the user
	/// @param[in] sExtension the extension of the file, without the dot ("xml"). Empty adds none.
	/// @param[in] sContent the bytes to write
	/// @param[in] sDone result
	void SaveFileDialog(const tString& sTitle, const tString& sName, const tString& sExtension, const tString& sContent, tOnFileSaved sDone);

}

#endif
