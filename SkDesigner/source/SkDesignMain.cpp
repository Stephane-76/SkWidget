//=============================================================================
// SkDesigner. Loads the frame and wires the modules together:
// SkDesignDrop (palette and drop), SkDesignPick (selection),
// SkDesignInspector (properties), SkDesignEdit (delete, undo, run).
//=============================================================================

#include "../include/SkDesignMain.hpp"
#include "../include/SkDesignDrop.hpp"
#include "../include/SkDesignEdit.hpp"
#include "../include/SkDesignFile.hpp"
#include "../include/SkDesignInspector.hpp"
#include "../include/SkDesignPages.hpp"
#include "../include/SkDesignXml.hpp"
#include "../include/SkDesignPick.hpp"
#include "../include/SkDesignRules.hpp"
#include "../include/SkDesignStyle.hpp"
#include "../include/SkDesignUndo.hpp"

#include <SkApplication.hpp>
#include <SkLabel.hpp>
#include <SkResourcePool.hpp>
#include <SkToggleButton.hpp>
#include <SkWidgetFactory.hpp>
#include <SkWindow.hpp>
using namespace SkRoot;
using namespace SkFormat;

namespace SkUI {

    void ShowStatus(tWindow* sWindow, const tString& sText) {
        tLabel* wStatus = sWindow->FindWidget<tLabel>("Status");
        if (wStatus == nullptr) {
            return;
        }
        wStatus->Text(sText);
        wStatus->InvalidateSelf();
    }

    tBool LoadDesigner(tWindow* sWindow) {
        tString wDir = SK_DESIGNER_DIR;
        tString wCssError;
        if (!ApplyStyles(sWindow, wCssError)) {
            tApplication::ConsoleError("SkDesigner: " + wCssError + "\n");
            return false;
        }
        if (!tWidgetFactory::LoadXml(sWindow->Root(), wDir + "/xml/shell.xml")) {
            return false;
        }
        ConnectPalette(sWindow);
        ConnectDrag(sWindow);
        ConnectUndoKeys(sWindow);
        ConnectFileCommands(sWindow);
        ConnectStyleCommands(sWindow);
        ConnectRuleEditor(sWindow);
        ConnectPages(sWindow);
        ConnectXmlView(sWindow);
        // Before the page is deleted, so undo records can release a detached widget. The
        // pages that are not shown free their widgets here too: they are not in the window.
        sWindow->OnClosing(ReleaseDesignPages);
        ConnectItemPaint(sWindow);
        ConnectProperties(sWindow);
        tWidget* wSurface = sWindow->FindWidget<tWidget>("Surface");
        if (wSurface != nullptr) {
            tDesignPick* wPick = new tDesignPick();
            wSurface->AddChildren(wPick);
            wSurface->ApplyFormat();
        }
        tToggleButton* wRun = sWindow->FindWidget<tToggleButton>("Run");
        if (wRun != nullptr) {
            wRun->Changed.Connect([sWindow](tToggleButton*, tBool sOn) {
                SetRunMode(sWindow, sOn);
            });
        }
        // A document starts with one empty page and the rule of that page. The panel is filled
        // once the rule editor exists, so both views show it.
        if (!DesignNew(sWindow)) {
            tApplication::ConsoleError("SkDesigner: no page to start with\n");
        }
        ShowStatus(sWindow, "Drag a widget onto the page.");
        return true;
    }

    tBool MainSkUI(tWindow* sWindow) {
        tResourceRoot* wResourceRoot = sWindow->ResourceRoot();
        // Shared icons first, then this application's svg/ so a local file wins.
        wResourceRoot->Directory(SK_DESIGNER_DIR);
        wResourceRoot->LoadSvgFrom(SK_SHARED_SVG_DIR);
        wResourceRoot->LoadSvg();
        //sWindow->Zoom(5.5);
        return LoadDesigner(sWindow);
    }

}
