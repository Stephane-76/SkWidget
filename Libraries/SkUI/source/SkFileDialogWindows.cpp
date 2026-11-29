//=============================================================================
// SkFileDialogWindows.cpp
// IFileOpenDialog and IFileSaveDialog (the Common Item Dialog of Vista and
// later). The dialog is modal on the active window: Show returns when the
// user answers, then the file is read or written and sDone is called.
//=============================================================================
#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shobjidl.h>
#include <wrl/client.h>

#include "SkFileDialog.hpp"
#include "SkApplication.hpp"

#include <cstdio>
#include <cwctype>
#include <fstream>
#include <iterator>
#include <string>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")

namespace SkUI {

	namespace {

		using Microsoft::WRL::ComPtr;

		std::wstring ToWide(const tString& sText) {
			if (sText.empty()) {
				return std::wstring();
			}
			int wSize = MultiByteToWideChar(CP_UTF8, 0, sText.data(), static_cast<int>(sText.size()), nullptr, 0);
			std::wstring wText(static_cast<size_t>(wSize), L'\0');
			MultiByteToWideChar(CP_UTF8, 0, sText.data(), static_cast<int>(sText.size()), wText.data(), wSize);
			return wText;
		}

		tString FromWide(const std::wstring& sText) {
			if (sText.empty()) {
				return tString();
			}
			int wSize = WideCharToMultiByte(CP_UTF8, 0, sText.data(), static_cast<int>(sText.size()), nullptr, 0, nullptr, nullptr);
			tString wText(static_cast<size_t>(wSize), '\0');
			WideCharToMultiByte(CP_UTF8, 0, sText.data(), static_cast<int>(sText.size()), wText.data(), wSize, nullptr, nullptr);
			return wText;
		}

		// COM must be initialized on the thread that shows the dialog. The
		// window may already have done it, in another mode: then the call
		// fails, nothing is undone here, and the dialog still works.
		class tComScope {
		public:
			tComScope() : m_Result(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE)) {}
			~tComScope() {
				if (SUCCEEDED(m_Result)) {
					CoUninitialize();
				}
			}
			tComScope(const tComScope&) = delete;
			tComScope& operator=(const tComScope&) = delete;
		private:
			HRESULT m_Result;
		};

		// The filter strings stay alive until Show returns: the caller owns
		// this object for the whole dialog.
		struct tFilter {
			std::wstring m_Extension;
			std::wstring m_Label;
			std::wstring m_Pattern;
			COMDLG_FILTERSPEC m_Specs[2] = {};
		};

		void ApplyFilter(IFileDialog* sDialog, const tString& sExtension, tFilter& sFilter) {
			sFilter.m_Extension = ToWide(sExtension);
			if (sFilter.m_Extension.empty()) {
				return;
			}
			std::wstring wUpper = sFilter.m_Extension;
			for (wchar_t& wChar : wUpper) {
				wChar = static_cast<wchar_t>(std::towupper(wChar));
			}
			sFilter.m_Label = wUpper + L" files (*." + sFilter.m_Extension + L")";
			sFilter.m_Pattern = L"*." + sFilter.m_Extension;
			sFilter.m_Specs[0] = { sFilter.m_Label.c_str(), sFilter.m_Pattern.c_str() };
			sFilter.m_Specs[1] = { L"All files", L"*.*" };
			sDialog->SetFileTypes(2, sFilter.m_Specs);
			sDialog->SetFileTypeIndex(1);
			// Adds the extension when the user types a name without one.
			sDialog->SetDefaultExtension(sFilter.m_Extension.c_str());
		}

		void LogFailure(const char* sWhat, HRESULT sResult) {
			char wCode[16];
			std::snprintf(wCode, sizeof(wCode), "0x%08lX", static_cast<unsigned long>(sResult));
			tApplication::ConsoleError(tString("SkFileDialog: ") + sWhat + " failed, HRESULT " + wCode + "\n");
		}

		// Shows the dialog on the active window. Returns the path the user
		// chose, empty when cancelled or on error.
		std::wstring Ask(IFileDialog* sDialog, const tString& sTitle, const tString& sExtension, FILEOPENDIALOGOPTIONS sOptions) {
			FILEOPENDIALOGOPTIONS wOptions = 0;
			sDialog->GetOptions(&wOptions);
			// A path on disk, not a library or a virtual item.
			sDialog->SetOptions(wOptions | FOS_FORCEFILESYSTEM | sOptions);
			if (!sTitle.empty()) {
				sDialog->SetTitle(ToWide(sTitle).c_str());
			}
			tFilter wFilter;
			ApplyFilter(sDialog, sExtension, wFilter);

			HRESULT wResult = sDialog->Show(GetActiveWindow());
			if (wResult == HRESULT_FROM_WIN32(ERROR_CANCELLED)) {
				return std::wstring();
			}
			if (FAILED(wResult)) {
				LogFailure("Show", wResult);
				return std::wstring();
			}
			ComPtr<IShellItem> wItem;
			wResult = sDialog->GetResult(&wItem);
			if (FAILED(wResult)) {
				LogFailure("GetResult", wResult);
				return std::wstring();
			}
			PWSTR wPath = nullptr;
			wResult = wItem->GetDisplayName(SIGDN_FILESYSPATH, &wPath);
			if (FAILED(wResult) || (wPath == nullptr)) {
				LogFailure("GetDisplayName", wResult);
				return std::wstring();
			}
			std::wstring wText(wPath);
			CoTaskMemFree(wPath);
			return wText;
		}

		tString FileNameOf(const std::wstring& sPath) {
			size_t wSlash = sPath.find_last_of(L"\\/");
			return FromWide((wSlash == std::wstring::npos) ? sPath : sPath.substr(wSlash + 1));
		}

	}

	void OpenFileDialog(const tString& sTitle, const tString& sExtension, tOnFileOpened sDone) {
		if (!sDone) {
			return;
		}
		tBool wOk = false;
		tString wName;
		tString wContent;
		{
			tComScope wCom;
			ComPtr<IFileOpenDialog> wDialog;
			HRESULT wResult = CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wDialog));
			if (FAILED(wResult)) {
				LogFailure("CoCreateInstance", wResult);
			} else {
				std::wstring wPath = Ask(wDialog.Get(), sTitle, sExtension, FOS_FILEMUSTEXIST | FOS_PATHMUSTEXIST);
				if (!wPath.empty()) {
					std::ifstream wFile(wPath, std::ios::binary);
					if (wFile.is_open()) {
						wContent.assign(std::istreambuf_iterator<char>(wFile), std::istreambuf_iterator<char>());
						wOk = !wFile.bad();
					}
					if (wOk) {
						wName = FileNameOf(wPath);
					} else {
						wContent.clear();
						tApplication::ConsoleError("SkFileDialog: cannot read " + FromWide(wPath) + "\n");
					}
				}
			}
		}
		sDone(wOk, wName, wContent);
	}

	void SaveFileDialog(const tString& sTitle, const tString& sName, const tString& sExtension, const tString& sContent, tOnFileSaved sDone) {
		if (!sDone) {
			return;
		}
		tBool wOk = false;
		tString wName;
		{
			tComScope wCom;
			ComPtr<IFileSaveDialog> wDialog;
			HRESULT wResult = CoCreateInstance(CLSID_FileSaveDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wDialog));
			if (FAILED(wResult)) {
				LogFailure("CoCreateInstance", wResult);
			} else {
				if (!sName.empty()) {
					wDialog->SetFileName(ToWide(sName).c_str());
				}
				std::wstring wPath = Ask(wDialog.Get(), sTitle, sExtension, FOS_OVERWRITEPROMPT | FOS_PATHMUSTEXIST);
				if (!wPath.empty()) {
					std::ofstream wFile(wPath, std::ios::binary | std::ios::trunc);
					if (wFile.is_open()) {
						wFile.write(sContent.data(), static_cast<std::streamsize>(sContent.size()));
						wFile.close();
						wOk = !wFile.fail();
					}
					if (wOk) {
						wName = FileNameOf(wPath);
					} else {
						tApplication::ConsoleError("SkFileDialog: cannot write " + FromWide(wPath) + "\n");
					}
				}
			}
		}
		sDone(wOk, wName);
	}

}

#endif
