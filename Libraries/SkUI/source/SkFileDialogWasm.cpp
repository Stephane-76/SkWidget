//=============================================================================
// SkFileDialogWasm.cpp
// Open and save a file in the browser.
//
// A page cannot read a path, only the bytes the user hands over. So:
//   open  an input type=file gives a File and the bytes are read from it.
//   save  showSaveFilePicker writes the file where the user chooses (Chromium).
//         Elsewhere the browser downloads it with the proposed name.
// The browser answers later, from its event loop. The result goes back to C++
// through the three SkUI_File* functions below, which the page calls with
// Module._SkUI_File*. A request id finds the sDone to call.
//
// The browser only starts a dialog from a user action. The functions work
// when called from a mouse or key handler, which is how the commands run.
// The sTitle of the dialog is not used: a browser has no title to set.
//=============================================================================
#ifdef __EMSCRIPTEN__

#include "SkFileDialog.hpp"

#include <emscripten.h>

#include <cstdlib>
#include <map>

namespace {

	typedef std::map<tInt, SkUI::tOnFileOpened> tMapOpened;
	typedef std::map<tInt, SkUI::tOnFileSaved> tMapSaved;

	tMapOpened& PendingOpen() {
		static tMapOpened sMap;
		return sMap;
	}

	tMapSaved& PendingSave() {
		static tMapSaved sMap;
		return sMap;
	}

	tInt NextRequest() {
		static tInt sNext = 0;
		return ++sNext;
	}

	tString MimeOf(const tString& sExtension) {
		if (sExtension == "xml") {
			return "application/xml";
		}
		return "text/plain";
	}

	// Adds the extension when the user does not give one
	tString WithExtension(const tString& sName, const tString& sExtension) {
		if (sExtension.empty()) {
			return sName;
		}
		tString aSuffix = "." + sExtension;
		if (sName.size() >= aSuffix.size() && sName.compare(sName.size() - aSuffix.size(), aSuffix.size(), aSuffix) == 0) {
			return sName;
		}
		return sName + aSuffix;
	}

	// The whole dialog lives here because the logic is browser code.
	// sMode 0 opens a file, 1 saves one.
	// Strings that return to C++ are copied into memory from SkUI_FileAlloc.
	// C++ owns them after the call and frees them.
	EM_JS(void, SkJsFileDialog, (int sMode, int sId, const char* sName, const char* sExtension, const char* sMime, const char* sContent, int sLength), {
		const ext = UTF8ToString(sExtension);
		const alloc = Module['_SkUI_FileAlloc'];
		const putBytes = (bytes) => {
			const ptr = alloc(bytes.length + 1);
			HEAPU8.set(bytes, ptr);
			HEAPU8[ptr + bytes.length] = 0;
			return ptr;
		};
		const putString = (text) => putBytes(new TextEncoder().encode(text));

		if (sMode == 0) {
			const input = document.createElement('input');
			input.type = 'file';
			if (ext) {
				input.accept = '.' + ext;
			}
			input.style.display = 'none';
			document.body.appendChild(input);
			let finished = false;
			const end = async (file) => {
				if (finished) {
					return;
				}
				finished = true;
				input.remove();
				if (!file) {
					Module['_SkUI_FileOpened'](sId, 0, 0, 0, 0);
					return;
				}
				try {
					const bytes = new Uint8Array(await file.arrayBuffer());
					const namePtr = putString(file.name);
					const dataPtr = putBytes(bytes);
					Module['_SkUI_FileOpened'](sId, 1, namePtr, dataPtr, bytes.length);
				} catch (e) {
					console.error('SkFileDialog: cannot read the file', e);
					Module['_SkUI_FileOpened'](sId, 0, 0, 0, 0);
				}
			};
			input.addEventListener('change', () => end(input.files && input.files[0]));
			input.addEventListener('cancel', () => end(null));
			input.click();
			return;
		}

		const name = UTF8ToString(sName);
		const mime = UTF8ToString(sMime);
		// The content is copied now: the C++ string is gone when the user answers.
		const blob = new Blob([HEAPU8.slice(sContent, sContent + sLength)], { type: mime });
		const report = (ok, savedName) => {
			Module['_SkUI_FileSaved'](sId, ok ? 1 : 0, ok ? putString(savedName) : 0);
		};
		const download = () => {
			const link = document.createElement('a');
			link.href = URL.createObjectURL(blob);
			link.download = name;
			link.style.display = 'none';
			document.body.appendChild(link);
			link.click();
			link.remove();
			setTimeout(() => URL.revokeObjectURL(link.href), 1000);
			// A download cannot be cancelled by the page, so it counts as saved.
			report(true, name);
		};
		if (window.showSaveFilePicker) {
			const options = { suggestedName: name };
			if (ext) {
				options.types = [{ description: ext.toUpperCase() + ' file', accept: { [mime]: ['.' + ext] } }];
			}
			window.showSaveFilePicker(options).then(async (handle) => {
				const writer = await handle.createWritable();
				await writer.write(blob);
				await writer.close();
				report(true, handle.name);
			}).catch((e) => {
				if (e && e.name === 'AbortError') {
					report(false, "");
				} else {
					console.error('SkFileDialog: picker failed, downloading instead', e);
					download();
				}
			});
		} else {
			download();
		}
	});

}

extern "C" {

	/// @brief Memory the page fills with bytes before it hands them to C++
	EMSCRIPTEN_KEEPALIVE char* SkUI_FileAlloc(int sSize) {
		return static_cast<char*>(std::malloc(static_cast<size_t>(sSize)));
	}

	/// @brief End of an open request. Takes ownership of sName and sContent.
	EMSCRIPTEN_KEEPALIVE void SkUI_FileOpened(int sId, int sOk, char* sName, char* sContent, int sLength) {
		tString aName = sName ? tString(sName) : tString();
		tString aContent = sContent ? tString(sContent, static_cast<size_t>(sLength)) : tString();
		std::free(sName);
		std::free(sContent);
		tMapOpened::iterator aFound = PendingOpen().find(sId);
		if (aFound == PendingOpen().end()) {
			return;
		}
		// Erase first: the callback may start another dialog.
		SkUI::tOnFileOpened aDone = aFound->second;
		PendingOpen().erase(aFound);
		if (aDone) {
			aDone(sOk != 0, aName, aContent);
		}
	}

	/// @brief End of a save request. Takes ownership of sName.
	EMSCRIPTEN_KEEPALIVE void SkUI_FileSaved(int sId, int sOk, char* sName) {
		tString aName = sName ? tString(sName) : tString();
		std::free(sName);
		tMapSaved::iterator aFound = PendingSave().find(sId);
		if (aFound == PendingSave().end()) {
			return;
		}
		SkUI::tOnFileSaved aDone = aFound->second;
		PendingSave().erase(aFound);
		if (aDone) {
			aDone(sOk != 0, aName);
		}
	}

}

namespace SkUI {

	void OpenFileDialog(const tString& /*sTitle*/, const tString& sExtension, tOnFileOpened sDone) {
		tInt aId = NextRequest();
		PendingOpen()[aId] = sDone;
		SkJsFileDialog(0, aId, "", sExtension.c_str(), "", nullptr, 0);
	}

	void SaveFileDialog(const tString& /*sTitle*/, const tString& sName, const tString& sExtension, const tString& sContent, tOnFileSaved sDone) {
		tInt aId = NextRequest();
		PendingSave()[aId] = sDone;
		tString aName = WithExtension(sName, sExtension);
		tString aMime = MimeOf(sExtension);
		SkJsFileDialog(1, aId, aName.c_str(), sExtension.c_str(), aMime.c_str(), sContent.data(), static_cast<int>(sContent.size()));
	}

}

#endif
