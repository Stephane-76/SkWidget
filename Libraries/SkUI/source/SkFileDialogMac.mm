//=============================================================================
// SkFileDialogMac.mm
// NSOpenPanel and NSSavePanel. The panel is application modal: the event loop
// of the window keeps running inside runModal, then sDone is called.
//=============================================================================
#ifdef __APPLE__

#import <Cocoa/Cocoa.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

#include "SkFileDialog.hpp"
#include "SkApplication.hpp"

namespace SkUI {

	namespace {

		NSString* ToNSString(const tString& sText) {
			NSString* wText = [NSString stringWithUTF8String:sText.c_str()];
			return (wText != nil) ? wText : @"";
		}

		tString FromNSString(NSString* sText) {
			const char* wUtf8 = (sText != nil) ? [sText UTF8String] : nullptr;
			return (wUtf8 != nullptr) ? tString(wUtf8) : tString();
		}

		// An empty extension offers every file.
		void RestrictToExtension(NSSavePanel* sPanel, const tString& sExtension) {
			if (sExtension.empty()) {
				return;
			}
			UTType* wType = [UTType typeWithFilenameExtension:ToNSString(sExtension)];
			if (wType != nil) {
				[sPanel setAllowedContentTypes:@[ wType ]];
			}
		}

		// runModal, started from the Save button's mouse-up, never delivers the
		// click to the "replace this file?" alert. That alert posts its events in
		// another run-loop mode. Pump the modes the panel and the alert use.
		NSModalResponse RunPanel(NSSavePanel* sPanel) {
			__block NSModalResponse wResult = NSModalResponseCancel;
			__block BOOL wFinished = NO;
			[sPanel beginWithCompletionHandler:^(NSModalResponse sResult) {
				wResult = sResult;
				wFinished = YES;
			}];
			NSRunLoopMode wModes[] = {
				NSModalPanelRunLoopMode,
				NSEventTrackingRunLoopMode,
				NSDefaultRunLoopMode
			};
			while (!wFinished) {
				BOOL wGot = NO;
				for (NSRunLoopMode wMode : wModes) {
					NSDate* wUntil = wGot ? [NSDate distantPast] : [NSDate dateWithTimeIntervalSinceNow:0.05];
					NSEvent* wEvent = [NSApp nextEventMatchingMask:NSEventMaskAny
					                                     untilDate:wUntil
					                                        inMode:wMode
					                                       dequeue:YES];
					if (wEvent != nil) {
						[NSApp sendEvent:wEvent];
						wGot = YES;
					}
				}
			}
			return wResult;
		}

	}

	void OpenFileDialog(const tString& sTitle, const tString& sExtension, tOnFileOpened sDone) {
		if (!sDone) {
			return;
		}
		// After the click that opened the dialog has finished, so the panel owns the mouse.
		tString wTitle = sTitle;
		tString wExtension = sExtension;
		dispatch_async(dispatch_get_main_queue(), ^{
			tBool wOk = false;
			tString wName;
			tString wContent;
			@autoreleasepool {
				NSOpenPanel* wPanel = [NSOpenPanel openPanel];
				[wPanel setCanChooseFiles:YES];
				[wPanel setCanChooseDirectories:NO];
				[wPanel setAllowsMultipleSelection:NO];
				if (!wTitle.empty()) {
					[wPanel setMessage:ToNSString(wTitle)];
				}
				RestrictToExtension(wPanel, wExtension);
				if (RunPanel(wPanel) == NSModalResponseOK) {
					NSURL* wUrl = [[wPanel URLs] firstObject];
					NSError* wError = nil;
					NSData* wData = (wUrl != nil) ? [NSData dataWithContentsOfURL:wUrl options:0 error:&wError] : nil;
					if (wData != nil) {
						wName = FromNSString([wUrl lastPathComponent]);
						wContent.assign(static_cast<const char*>([wData bytes]), [wData length]);
						wOk = true;
					} else {
						tApplication::ConsoleError("SkFileDialog: cannot read the file. " + FromNSString([wError localizedDescription]) + "\n");
					}
				}
			}
			sDone(wOk, wName, wContent);
		});
	}

	void SaveFileDialog(const tString& sTitle, const tString& sName, const tString& sExtension, const tString& sContent, tOnFileSaved sDone) {
		if (!sDone) {
			return;
		}
		// After the click that opened the dialog has finished, so the panel owns the mouse.
		tString wTitle = sTitle;
		tString wNameIn = sName;
		tString wExtension = sExtension;
		tString wContent = sContent;
		dispatch_async(dispatch_get_main_queue(), ^{
			tBool wOk = false;
			tString wName;
			@autoreleasepool {
				NSSavePanel* wPanel = [NSSavePanel savePanel];
				[wPanel setCanCreateDirectories:YES];
				if (!wTitle.empty()) {
					[wPanel setMessage:ToNSString(wTitle)];
				}
				if (!wNameIn.empty()) {
					[wPanel setNameFieldStringValue:ToNSString(wNameIn)];
				}
				RestrictToExtension(wPanel, wExtension);
				if (RunPanel(wPanel) == NSModalResponseOK) {
					NSURL* wUrl = [wPanel URL];
					NSError* wError = nil;
					NSData* wData = [NSData dataWithBytes:wContent.data() length:wContent.size()];
					if ((wUrl != nil) && [wData writeToURL:wUrl options:NSDataWritingAtomic error:&wError]) {
						wName = FromNSString([wUrl lastPathComponent]);
						wOk = true;
					} else {
						tApplication::ConsoleError("SkFileDialog: cannot write the file. " + FromNSString([wError localizedDescription]) + "\n");
					}
				}
			}
			sDone(wOk, wName);
		});
	}

}

#endif
