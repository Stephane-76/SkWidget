//=============================================================================
// SkMenuBarMac.mm
// macOS system menu built from a MenuBar widget. A menuapp fills the
// application menu above Quit. Every other button becomes its own menu.
// Choosing a leaf emits that button's MenuItemActivated.
//=============================================================================
#ifdef __APPLE__

#import <Cocoa/Cocoa.h>

#include "SkButton.hpp"
#include "SkWindow.hpp"

#include <vector>

using namespace SkRoot;

namespace SkUI {

	namespace {

		struct tMacMenuLeaf {
			tButton* m_Button = nullptr;
			tMenuItem* m_Item = nullptr;
		};

		std::vector<tMacMenuLeaf>& MacMenuLeaves() {
			static std::vector<tMacMenuLeaf> sLeaves;
			return sLeaves;
		}

		tBool& MacMenuInstalled() {
			static tBool sInstalled = false;
			return sInstalled;
		}

	}

	void DispatchMacMenuItem(NSInteger sId) {
		std::vector<tMacMenuLeaf>& wLeaves = MacMenuLeaves();
		if ((sId <= 0) || (sId > static_cast<NSInteger>(wLeaves.size()))) {
			return;
		}
		tMacMenuLeaf& wLeaf = wLeaves[static_cast<size_t>(sId) - 1];
		if ((wLeaf.m_Button == nullptr) || (wLeaf.m_Item == nullptr)) {
			return;
		}
		wLeaf.m_Button->MenuItemActivated.Emit(wLeaf.m_Button, wLeaf.m_Item);
	}

}

@interface SkMacMenuTarget : NSObject
- (void)activateItem:(id)sender;
@end

@implementation SkMacMenuTarget
- (void)activateItem:(id)sender {
	SkUI::DispatchMacMenuItem([(NSMenuItem*)sender tag]);
}
@end

namespace SkUI {

	namespace {

		SkMacMenuTarget* g_MacMenuTarget = nil;

		NSString* CocoaString(const tString& sText) {
			NSString* wText = [NSString stringWithUTF8String:sText.c_str()];
			return (wText != nil) ? wText : @"";
		}

		// 16-point template image. The alpha of the SVG is the mask, so the
		// menu tints it, including the white glyph of a highlighted row.
		NSImage* MenuIcon(tMenuItem* sItem) {
			if ((sItem == nullptr) || sItem->Svg().empty()) {
				return nil;
			}
			tWindow* wWindow = tWindow::Instance();
			if ((wWindow == nullptr) || (wWindow->ResourceRoot() == nullptr)) {
				return nil;
			}
			const int wPixels = 32;
			const int wRow = wPixels * 4;
			std::vector<uint8_t> wBytes(static_cast<size_t>(wPixels) * static_cast<size_t>(wRow));
			if (!wWindow->ResourceRoot()->RasterSvg(sItem->Svg(), wPixels, wBytes.data(), wRow)) {
				return nil;
			}
			CGColorSpaceRef wSpace = CGColorSpaceCreateDeviceRGB();
			CFDataRef wData = CFDataCreate(kCFAllocatorDefault, wBytes.data(), static_cast<CFIndex>(wBytes.size()));
			CGDataProviderRef wProvider = (wData != nullptr) ? CGDataProviderCreateWithCFData(wData) : nullptr;
			CGImageRef wImage = nullptr;
			if (wProvider != nullptr) {
				CGBitmapInfo wBitmapInfo = static_cast<CGBitmapInfo>(kCGBitmapByteOrder32Little) | static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedFirst);
				wImage = CGImageCreate(wPixels, wPixels, 8, 32, wRow, wSpace, wBitmapInfo,
					wProvider, nullptr, true, kCGRenderingIntentDefault);
			}
			NSImage* wCocoa = nil;
			if (wImage != nullptr) {
				wCocoa = [[NSImage alloc] initWithCGImage:wImage size:NSMakeSize(16, 16)];
				[wCocoa setTemplate:YES];
				CGImageRelease(wImage);
			}
			if (wProvider != nullptr) {
				CGDataProviderRelease(wProvider);
			}
			if (wData != nullptr) {
				CFRelease(wData);
			}
			CGColorSpaceRelease(wSpace);
			return wCocoa;
		}

		void AttachIcon(NSMenuItem* sMade, tMenuItem* sItem) {
			NSImage* wImage = MenuIcon(sItem);
			if (wImage == nil) {
				return;
			}
			[sMade setImage:wImage];
			[wImage release];
		}

		// One XML item, retained. The caller releases it. A parent item becomes a submenu.
		NSMenuItem* MakeItem(tButton* sButton, tMenuItem* sItem) {
			NSString* wTitle = CocoaString(sItem->Label());
			if (sItem->Label() == "-") {
				return [[NSMenuItem separatorItem] retain];
			}
			if (sItem->Count() > 0) {
				NSMenuItem* wParent = [[NSMenuItem alloc] initWithTitle:wTitle action:nil keyEquivalent:@""];
				NSMenu* wSub = [[NSMenu alloc] initWithTitle:wTitle];
				for (tInt wIndex = 0; wIndex < static_cast<tInt>(sItem->Count()); wIndex++) {
					tMenuItem* wChildItem = sItem->MenuItem(wIndex);
					if (wChildItem == nullptr) {
						continue;
					}
					NSMenuItem* wChild = MakeItem(sButton, wChildItem);
					[wSub addItem:wChild];
					[wChild release];
				}
				[wParent setSubmenu:wSub];
				[wSub release];
				AttachIcon(wParent, sItem);
				return wParent;
			}
			MacMenuLeaves().push_back({ sButton, sItem });
			NSMenuItem* wLeaf = [[NSMenuItem alloc] initWithTitle:wTitle action:@selector(activateItem:) keyEquivalent:@""];
			[wLeaf setTarget:g_MacMenuTarget];
			[wLeaf setTag:static_cast<NSInteger>(MacMenuLeaves().size())];
			AttachIcon(wLeaf, sItem);
			return wLeaf;
		}

		void FillMenu(NSMenu* sMenu, tButton* sButton, tMenuItem* sRoot) {
			if (sRoot == nullptr) {
				return;
			}
			for (tInt wIndex = 0; wIndex < static_cast<tInt>(sRoot->Count()); wIndex++) {
				tMenuItem* wItem = sRoot->MenuItem(wIndex);
				if (wItem == nullptr) {
					continue;
				}
				NSMenuItem* wMade = MakeItem(sButton, wItem);
				[sMenu addItem:wMade];
				[wMade release];
			}
		}

	}

	void InstallMacMenuBar(tWidget* sBar) {
		if ((sBar == nullptr) || MacMenuInstalled()) {
			return;
		}
		NSMenu* wBar = [NSApp mainMenu];
		if ((wBar == nil) || ([wBar numberOfItems] == 0)) {
			return;
		}
		if (g_MacMenuTarget == nil) {
			g_MacMenuTarget = [[SkMacMenuTarget alloc] init];
		}
		NSMenu* wAppMenu = [[wBar itemAtIndex:0] submenu];
		tWidget::tVectorWidget wChildren;
		sBar->RenumOrder(wChildren);
		for (tWidget* wChild : wChildren) {
			tButton* wButton = dynamic_cast<tButton*>(wChild);
			if ((wButton == nullptr) || !wButton->HasMenu()) {
				continue;
			}
			tMenuItem* wRoot = wButton->MenuItems();
			if (dynamic_cast<tMenuApp*>(wButton) != nullptr) {
				// Above Quit. A separator keeps the application commands apart.
				if ((wAppMenu != nil) && (wRoot != nullptr) && (wRoot->Count() > 0)) {
					tInt wCount = static_cast<tInt>(wRoot->Count());
					for (tInt wIndex = 0; wIndex < wCount; wIndex++) {
						tMenuItem* wItem = wRoot->MenuItem(wIndex);
						if (wItem == nullptr) {
							continue;
						}
						NSMenuItem* wMade = MakeItem(wButton, wItem);
						[wAppMenu insertItem:wMade atIndex:wIndex];
						[wMade release];
					}
					[wAppMenu insertItem:[NSMenuItem separatorItem] atIndex:wCount];
				}
				continue;
			}
			tString wTitle = wButton->Text();
			if (wTitle.empty()) {
				wTitle = "Menu";
			}
			NSString* wCocoaTitle = CocoaString(wTitle);
			if ([wBar itemWithTitle:wCocoaTitle] != nil) {
				continue;
			}
			NSMenuItem* wTop = [[NSMenuItem alloc] initWithTitle:wCocoaTitle action:nil keyEquivalent:@""];
			NSMenu* wMenu = [[NSMenu alloc] initWithTitle:wCocoaTitle];
			FillMenu(wMenu, wButton, wRoot);
			[wBar addItem:wTop];
			[wBar setSubmenu:wMenu forItem:wTop];
			[wTop release];
			[wMenu release];
		}
		MacMenuInstalled() = true;
		// The menu already belongs to NSApp. Setting it again makes the bar show the new titles.
		[NSApp setMainMenu:wBar];
	}

}

#endif
