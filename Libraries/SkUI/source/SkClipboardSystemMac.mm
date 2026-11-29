//=============================================================================
// SkClipboardSystemMac.mm
// macOS clipboard: the general NSPasteboard, plain text only
// (NSPasteboardTypeString). Read and write are synchronous. Since macOS 15
// the system may show a notice when an application reads the pasteboard
// without a user action, but the read is not blocked.
//=============================================================================
#ifdef __APPLE__

#import <Cocoa/Cocoa.h>

#include "SkClipboardSystem.hpp"
#include "SkClipboard.hpp"

namespace SkUI {

	namespace {

		tBool ReadMacClipboard(tString& oText) {
			@autoreleasepool {
				NSString* wString = [[NSPasteboard generalPasteboard] stringForType:NSPasteboardTypeString];
				oText = (wString != nil) ? tString([wString UTF8String]) : tString();
			}
			return(true);
		}

		tBool WriteMacClipboard(const tString& sText) {
			@autoreleasepool {
				NSPasteboard* wPasteboard = [NSPasteboard generalPasteboard];
				NSString* wString = [NSString stringWithUTF8String:sText.c_str()];
				if (wString == nil) {
					// Not valid UTF-8: nothing to give to the system.
					return(false);
				}
				[wPasteboard clearContents];
				return([wPasteboard setString:wString forType:NSPasteboardTypeString] == YES);
			}
		}

	}

	void InstallSystemClipboard() {
		tClipboard::System(&ReadMacClipboard, &WriteMacClipboard);
	}

}

#endif
