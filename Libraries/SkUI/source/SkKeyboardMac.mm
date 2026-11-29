//=============================================================================
// SkKeyboardMac.mm
// A local monitor of the key presses keeps, for the last one, the character
// without modifiers and the character with them. The monitor runs before the
// event reaches the Skia window, so the answer is ready when onChar is called.
//=============================================================================
#ifdef __APPLE__

#import <Cocoa/Cocoa.h>

#include "SkKeyboardMac.hpp"

namespace SkUI {

	namespace {

		// 0 when the last key press has nothing to replace.
		tInt gBase = 0;
		tInt gTyped = 0;
		tBool gInstalled = false;

		// One printable UTF-16 unit. An empty text is a dead key (Option+E waits for a letter).
		// The arrows and the function keys are in the private use area of AppKit.
		tBool PrintableUnit(NSString* sText, tInt& oUnit) {
			if ((sText == nil) || ([sText length] != 1)) {
				return(false);
			}
			unichar wUnit = [sText characterAtIndex:0];
			if ((wUnit < 0x20) || (wUnit == 0x7F) || ((wUnit >= 0xF700) && (wUnit <= 0xF8FF))) {
				return(false);
			}
			oUnit = static_cast<tInt>(wUnit);
			return(true);
		}

	}

	void InstallMacKeyCharacters() {
		if (gInstalled) {
			return;
		}
		gInstalled = true;
		[NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent*(NSEvent* sEvent) {
			tInt wBase = 0;
			tInt wTyped = 0;
			if (PrintableUnit([sEvent charactersIgnoringModifiers], wBase) && PrintableUnit([sEvent characters], wTyped)) {
				gBase = wBase;
				gTyped = wTyped;
			} else {
				gBase = 0;
				gTyped = 0;
			}
			// The event goes on to the window as usual.
			return(sEvent);
		}];
	}

	tBool MacTypedCharacter(tInt sBase, tInt& sTyped) {
		if ((gBase == 0) || (gBase != sBase) || (gTyped == gBase)) {
			return(false);
		}
		sTyped = gTyped;
		return(true);
	}

}

#endif
