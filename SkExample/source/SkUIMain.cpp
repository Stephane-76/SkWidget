//=============================================================================
// SkExample sample.
// xml/shell.xml is the frame, every screen and the styles. tScreenManager
// swaps the screens inside the Content area of the shell.
//=============================================================================

#include "../include/SkUIMain.hpp"
#include "../include/screens/SkScreenHome.hpp"
#include "../include/screens/SkScreenLayout.hpp"
#include "../include/screens/SkScreenSettings.hpp"

#include <SkButton.hpp>
#include <SkFile.hpp>
#include <SkLabel.hpp>
#include <SkLemonFormatInterface.hpp>
#include <SkResourcePool.hpp>
#include <SkScreenManager.hpp>
#include <SkWidgetFactory.hpp>
#include <SkWindow.hpp>

#include <iostream>
#include <vector>

using namespace SkRoot;
using namespace SkFormat;

namespace SkUI {

#if defined(__APPLE__)
    // Defined in SkMenuBarMac.mm. A null bar only clears the pointers.
    void InstallMacMenuBar(tWidget* sBar, tScreenManager* sManager, tWindow* sWindow);
#endif

namespace {

    // Linux and the browser draw the menu bar. macOS and Windows will use the system menu.
    tBool DrawnMenuBar() {
#if defined(__linux__) || defined(__EMSCRIPTEN__)
        return true;
#else
        return false;
#endif
    }

    // A leaf opens a screen when its label is a screen id. Anything else is reported.
    void ActivateMenuItem(tWindow* sWindow, tScreenManager* sManager, tMenuItem* sItem) {
        if (sItem == nullptr) {
            return;
        }
        tString wLabel = sItem->Label();
        if (sManager->Screen(wLabel) != nullptr) {
            sManager->Show(wLabel);
            return;
        }
        ShowStatus(sWindow, "Menu: " + wLabel);
    }

    // Every button of the shell bar is a menu. MenuApp is the application menu.
    void ConnectMenuBar(tWindow* sWindow, tScreenManager* sManager) {
        tWidget* wBar = sWindow->FindWidget<tWidget>("MenuBar");
#if defined(__APPLE__)
        InstallMacMenuBar(wBar, sManager, sWindow);
#endif
#if defined(_WIN32)
        InstallWindowsMenuBar(wBar);
#endif
        if (wBar == nullptr) {
            return;
        }
        if (!DrawnMenuBar()) {
            wBar->Visible(false);
        }
        tWidget::tVectorWidget wChildren;
        wBar->RenumOrder(wChildren);
        for (tWidget* wChild : wChildren) {
            tButton* wButton = dynamic_cast<tButton*>(wChild);
            if ((wButton == nullptr) || !wButton->HasMenu()) {
                continue;
            }
            wButton->MenuItemActivated.Connect([sWindow, sManager](tButton*, tMenuItem* sItem) {
                ActivateMenuItem(sWindow, sManager, sItem);
            });
        }
    }

    // Shell buttons: one per screen. The manager does the switch and reports it.
    void ConnectNavBar(tWindow* sWindow, tScreenManager* sManager) {
        struct tNav { const tChar* m_Button; const tChar* m_Screen; };
        const tNav wNavs[] = { { "NavHome", "Home" }, { "NavSettings", "Settings" }, { "NavLayout", "Layout" },
                              { "NavAlpha", "Alpha" }, { "NavBeta", "Beta" }, { "NavGamma", "Gamma" } };
        for (const tNav& wNav : wNavs) {
            tButton* wButton = sWindow->FindWidget<tButton>(wNav.m_Button);
            if (wButton == nullptr) {
                continue;
            }
            tString wScreen = wNav.m_Screen;
            wButton->Clicked.Connect([sManager, wScreen](tButton*) { sManager->Show(wScreen); });
        }
        sManager->ScreenChanged.Connect([sWindow](tScreen* sScreen) {
            ShowStatus(sWindow, "Screen: " + sScreen->Id());
        });
    }

    // Alpha, Beta and Gamma each have an Action button with the same id:
    // the lookup is made inside the screen, so the ids never meet.
    void ConnectMultiScreens(tScreenManager* sManager) {
        struct tNext { const tChar* m_Screen; const tChar* m_Next; };
        const tNext wNexts[] = { { "Alpha", "Beta" }, { "Beta", "Alpha" }, { "Gamma", "Alpha" } };
        for (const tNext& wNext : wNexts) {
            tScreen* wScreen = sManager->Screen(wNext.m_Screen);
            if ((wScreen == nullptr) || !wScreen->Load()) {
                continue;
            }
            tButton* wAction = wScreen->Find<tButton>("Action");
            if (wAction == nullptr) {
                continue;
            }
            tString wTarget = wNext.m_Next;
            wAction->Clicked.Connect([sManager, wTarget](tButton*) { sManager->Show(wTarget); });
        }
    }

    // Compiles every window <style> of shell.xml into the shared pool.
    // A style inside a <screen> stays with that screen. Menus, popups and modals
    // leave the screen tree while open, so the shell sheet stays global.
    tBool CompileFileStyle(tScreenManager* sManager, const tString& sPath) {
        std::vector<tString> wIds;
        tString wStyle;
        if (!tWidgetFactory::ListScreens(sPath, wIds, wStyle)) {
            return false;
        }
        if (wStyle.empty()) {
            return true;
        }
        tString wText = sManager->Variables() + wStyle;
        tLemonFormatInterface wCompiler;
        if (!wCompiler.Compil(wText.c_str())) {
            std::cerr << "SkExample: style of " << sPath << ": " << wCompiler.ErrorWithDetail() << std::endl;
            return false;
        }
        sManager->ShareVariables(wStyle);
        return true;
    }

    // The shown screen's widgets belong to the window tree. The manager is
    // deleted from OnClosing, before that tree, so detached screens and their
    // signals are released too.
    tScreenManager* g_ScreenManager = nullptr;

    void ReleaseScreens() {
#if defined(__APPLE__)
        InstallMacMenuBar(nullptr, nullptr, nullptr);
#endif
        delete g_ScreenManager;
        g_ScreenManager = nullptr;
    }

} // namespace

    void ShowStatus(tWindow* sWindow, const tString& sText) {
        tLabel* wStatus = sWindow->FindWidget<tLabel>("Status");
        if (wStatus == nullptr) {
            return;
        }
        wStatus->Text(sText);
        wStatus->InvalidateSelf();
    }

    tBool LoadExample(tWindow* sWindow) {
        tString wDir = SK_EXAMPLE_DIR;
        // The manager is built first: it compiles the <style> blocks of shell.xml
        // and shares the variables, so a screen style can use var().
        g_ScreenManager = new tScreenManager(nullptr);
        sWindow->OnClosing(ReleaseScreens);
        tString wShell = wDir + "/xml/shell.xml";
        if (!CompileFileStyle(g_ScreenManager, wShell)) {
            return false;
        }
        if (!tWidgetFactory::LoadXml(sWindow->Root(), wShell)) {
            return false;
        }
        // A file that is only styles and screens has no frame. The screens fill the window.
        tWidget* wContent = sWindow->FindWidget<tWidget>("Content");
        if (wContent == nullptr) {
            wContent = sWindow->Root();
        }
        g_ScreenManager->Content(wContent);
        g_ScreenManager->Add(new tScreenHome(wDir + "/xml"));
        g_ScreenManager->Add(new tScreenSettings(wDir + "/xml"));
        g_ScreenManager->Add(new tScreenLayout(wDir + "/xml"));
        g_ScreenManager->Add(new tScreen("Alpha", wShell, "Alpha"));
        g_ScreenManager->Add(new tScreen("Beta", wShell, "Beta"));
        g_ScreenManager->Add(new tScreen("Gamma", wShell, "Gamma"));
        g_ScreenManager->Add(new tScreen("Design", wShell, "Design"));
        ConnectMultiScreens(g_ScreenManager);
        ConnectMenuBar(sWindow, g_ScreenManager);
        ConnectNavBar(sWindow, g_ScreenManager);
        return g_ScreenManager->Show("Home");

        
    }

    tBool MainSkUI(tWindow* sWindow) {
        
        // Load Resource
        tResourceRoot* wResourceRoot = sWindow->ResourceRoot();

        // Native: the source tree. Browser: the memory file system the page filled.
        // Shared icons first, then this application's svg/ so a local file wins.
        wResourceRoot->Directory(SK_EXAMPLE_DIR);
        wResourceRoot->LoadSvgFrom(SK_SHARED_SVG_DIR);
        wResourceRoot->LoadSvg();
        return LoadExample(sWindow);
    }

}
