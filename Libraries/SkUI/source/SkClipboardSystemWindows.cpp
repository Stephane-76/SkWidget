//=============================================================================
// SkClipboardSystemWindows.cpp
// Windows clipboard: CF_UNICODETEXT, plain text only. The Win32 calls are
// synchronous. OpenClipboard fails while another process holds the
// clipboard, so it is tried a few times, a few milliseconds apart, then
// given up.
//
// The clipboard needs an owner window: EmptyClipboard with a null owner makes
// SetClipboardData fail. A hidden message-only window is the owner, so the
// bridge does not depend on a window of the application.
//
// Windows stores line breaks as CRLF. The text is written with CRLF and read
// as it is: tClipboard::Refresh compares without the difference.
//=============================================================================
#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "SkClipboardSystem.hpp"
#include "SkClipboard.hpp"

#include <cstring>
#include <string>

#pragma comment(lib, "user32.lib")

namespace SkUI {

	namespace {

		const int kOpenTryCount = 10;
		const DWORD kOpenTryWaitMs = 10;

		// Owner of the clipboard. Created on first use, never destroyed (one per process).
		HWND ClipboardOwner() {
			static HWND sOwner = nullptr;
			if (sOwner == nullptr) {
				sOwner = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, GetModuleHandleW(nullptr), nullptr);
			}
			return(sOwner);
		}

		// The clipboard is open for this process until the destructor.
		class tOpenClipboard {
			private:
				bool m_Open;
			public:
				tOpenClipboard() : m_Open(false) {
					HWND wOwner = ClipboardOwner();
					for (int wTry = 0; wTry < kOpenTryCount; wTry++) {
						if (OpenClipboard(wOwner) != FALSE) {
							m_Open = true;
							break;
						}
						Sleep(kOpenTryWaitMs);
					}
				}
				~tOpenClipboard() {
					if (m_Open) {
						CloseClipboard();
					}
				}
				bool IsOpen() const { return(m_Open); }
		};

		std::wstring Utf8ToWide(const tString& sText, bool& oOk) {
			oOk = true;
			if (sText.empty()) {
				return(std::wstring());
			}
			int wSize = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, sText.c_str(), static_cast<int>(sText.size()), nullptr, 0);
			if (wSize <= 0) {
				oOk = false;
				return(std::wstring());
			}
			std::wstring wResult(static_cast<size_t>(wSize), L'\0');
			MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, sText.c_str(), static_cast<int>(sText.size()), &wResult[0], wSize);
			return(wResult);
		}

		tString WideToUtf8(const wchar_t* sText, size_t sLength) {
			if ((sText == nullptr) || (sLength == 0)) {
				return(tString());
			}
			int wSize = WideCharToMultiByte(CP_UTF8, 0, sText, static_cast<int>(sLength), nullptr, 0, nullptr, nullptr);
			if (wSize <= 0) {
				return(tString());
			}
			tString wResult(static_cast<size_t>(wSize), '\0');
			WideCharToMultiByte(CP_UTF8, 0, sText, static_cast<int>(sLength), &wResult[0], wSize, nullptr, nullptr);
			return(wResult);
		}

		// "\n" becomes "\r\n". A "\r\n" already there stays as it is.
		std::wstring ToCrLf(const std::wstring& sText) {
			std::wstring wResult;
			wResult.reserve(sText.size() + sText.size() / 8);
			for (size_t wIndex = 0; wIndex < sText.size(); wIndex++) {
				wchar_t wChar = sText[wIndex];
				if ((wChar == L'\n') && ((wIndex == 0) || (sText[wIndex - 1] != L'\r'))) {
					wResult.push_back(L'\r');
				}
				wResult.push_back(wChar);
			}
			return(wResult);
		}

		tBool ReadWindowsClipboard(tString& oText) {
			oText.clear();
			// No text on the clipboard (an image, a file): not an error, nothing to read.
			if (IsClipboardFormatAvailable(CF_UNICODETEXT) == FALSE) {
				return(true);
			}
			tOpenClipboard wClipboard;
			if (!wClipboard.IsOpen()) {
				// Held by another process: the caller keeps its own content.
				return(false);
			}
			HANDLE wHandle = GetClipboardData(CF_UNICODETEXT);
			if (wHandle == nullptr) {
				return(true);
			}
			const wchar_t* wText = static_cast<const wchar_t*>(GlobalLock(wHandle));
			if (wText == nullptr) {
				return(false);
			}
			// The block can be larger than the text: the text ends at the first null.
			size_t wMax = GlobalSize(wHandle) / sizeof(wchar_t);
			size_t wLength = 0;
			while ((wLength < wMax) && (wText[wLength] != L'\0')) {
				wLength++;
			}
			oText = WideToUtf8(wText, wLength);
			GlobalUnlock(wHandle);
			return(true);
		}

		tBool WriteWindowsClipboard(const tString& sText) {
			bool wOk = true;
			std::wstring wWide = ToCrLf(Utf8ToWide(sText, wOk));
			if (!wOk) {
				// Not valid UTF-8: nothing to give to the system.
				return(false);
			}
			// The system owns the block after SetClipboardData succeeds.
			HGLOBAL wMemory = GlobalAlloc(GMEM_MOVEABLE, (wWide.size() + 1) * sizeof(wchar_t));
			if (wMemory == nullptr) {
				return(false);
			}
			wchar_t* wDest = static_cast<wchar_t*>(GlobalLock(wMemory));
			if (wDest == nullptr) {
				GlobalFree(wMemory);
				return(false);
			}
			if (!wWide.empty()) {
				memcpy(wDest, wWide.c_str(), wWide.size() * sizeof(wchar_t));
			}
			wDest[wWide.size()] = L'\0';
			GlobalUnlock(wMemory);

			tOpenClipboard wClipboard;
			if (!wClipboard.IsOpen()) {
				GlobalFree(wMemory);
				return(false);
			}
			if (EmptyClipboard() == FALSE) {
				GlobalFree(wMemory);
				return(false);
			}
			if (SetClipboardData(CF_UNICODETEXT, wMemory) == nullptr) {
				GlobalFree(wMemory);
				return(false);
			}
			return(true);
		}

	}

	void InstallSystemClipboard() {
		tClipboard::System(&ReadWindowsClipboard, &WriteWindowsClipboard);
	}

}

#endif
