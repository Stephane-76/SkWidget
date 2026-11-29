//=============================================================================
// macOS system menu. Titles and items come from the shell MenuBar.
// A <menuapp> fills the application menu (above Quit).
// Every other button becomes its own menu.
//=============================================================================

#import <Cocoa/Cocoa.h>

#include <SkButton.hpp>
#include <SkScreenManager.hpp>

#include "../include/SkUIMain.hpp"

using namespace SkUI;

// The menu item does not retain its target. This object lives for the process.
static tScreenManager* g_Screens = nullptr;
static tWindow* g_Window = nullptr;
static tBool g_Installed = false;

@interface SkCanvasMenuTarget : NSObject
- (void)activateItem:(id)sender;
@end

@implementation SkCanvasMenuTarget
- (void)activateItem:(id)sender {
    if ((g_Screens == nullptr) || (g_Window == nullptr)) {
        return;
    }
    NSString* wTitle = [(NSMenuItem*)sender title];
    if (wTitle == nil) {
        return;
    }
    tString wLabel([wTitle UTF8String]);
    if (g_Screens->Screen(wLabel) != nullptr) {
        g_Screens->Show(wLabel);
        return;
    }
    ShowStatus(g_Window, "Menu: " + wLabel);
}
@end

static SkCanvasMenuTarget* g_Target = nil;

namespace {

    NSString* CocoaString(const tString& sText) {
        return [NSString stringWithUTF8String:sText.c_str()];
    }

    // One XML item, retained. The caller releases it. A parent item becomes a submenu.
    NSMenuItem* MakeItem(tMenuItem* sItem) {
        NSString* wTitle = CocoaString(sItem->Label());
        if (sItem->Count() > 0) {
            NSMenuItem* wParent = [[NSMenuItem alloc] initWithTitle:wTitle action:nil keyEquivalent:@""];
            NSMenu* wSub = [[NSMenu alloc] initWithTitle:wTitle];
            for (tInt wIndex = 0; wIndex < tInt(sItem->Count()); wIndex++) {
                NSMenuItem* wChild = MakeItem(sItem->MenuItem(wIndex));
                [wSub addItem:wChild];
                [wChild release];
            }
            [wParent setSubmenu:wSub];
            [wSub release];
            return wParent;
        }
        NSMenuItem* wLeaf = [[NSMenuItem alloc] initWithTitle:wTitle action:@selector(activateItem:) keyEquivalent:@""];
        [wLeaf setTarget:g_Target];
        return wLeaf;
    }

    void FillMenu(NSMenu* sMenu, tMenuItem* sRoot) {
        for (tInt wIndex = 0; wIndex < tInt(sRoot->Count()); wIndex++) {
            NSMenuItem* wItem = MakeItem(sRoot->MenuItem(wIndex));
            [sMenu addItem:wItem];
            [wItem release];
        }
    }

}

namespace SkUI {

    void InstallMacMenuBar(tWidget* sBar, tScreenManager* sManager, tWindow* sWindow) {
        g_Screens = sManager;
        g_Window = sWindow;
        if ((sBar == nullptr) || (sManager == nullptr) || g_Installed) {
            return;
        }
        if (g_Target == nil) {
            g_Target = [[SkCanvasMenuTarget alloc] init];
        }
        NSMenu* wBar = [NSApp mainMenu];
        if ((wBar == nil) || ([wBar numberOfItems] == 0)) {
            return;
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
                if ((wAppMenu != nil) && (wRoot->Count() > 0)) {
                    for (tInt wIndex = 0; wIndex < tInt(wRoot->Count()); wIndex++) {
                        NSMenuItem* wItem = MakeItem(wRoot->MenuItem(wIndex));
                        [wAppMenu insertItem:wItem atIndex:wIndex];
                        [wItem release];
                    }
                    [wAppMenu insertItem:[NSMenuItem separatorItem] atIndex:wRoot->Count()];
                }
                continue;
            }
            NSString* wTitle = CocoaString(wButton->Text());
            if ([wBar itemWithTitle:wTitle] != nil) {
                continue;
            }
            NSMenuItem* wTop = [[NSMenuItem alloc] initWithTitle:wTitle action:nil keyEquivalent:@""];
            NSMenu* wMenu = [[NSMenu alloc] initWithTitle:wTitle];
            FillMenu(wMenu, wRoot);
            [wBar addItem:wTop];
            [wBar setSubmenu:wMenu forItem:wTop];
            [wTop release];
            [wMenu release];
        }
        g_Installed = true;
    }

}
