//=============================================================================
// SkDesignFile.cpp
//=============================================================================
#include "../include/SkDesignFile.hpp"
#include "../include/SkDesignMain.hpp"
#include "../include/SkDesignState.hpp"
#include "../include/SkDesignXml.hpp"

#include <SkButton.hpp>
#include <SkFileDialog.hpp>
#include <SkWindow.hpp>

using namespace SkRoot;
using namespace SkFormat;

namespace SkUI {

namespace {

    // The extension of a design file. The dialogs offer only this one.
    const tChar* const kDesignExtension = "xml";

    void SaveDocument(tWindow* sWindow) {
        tString wName = DesignState().m_FileName;
        if (wName == "") {
            wName = tString("design.") + kDesignExtension;
        }
        SaveFileDialog("Save the design", wName, kDesignExtension, DesignToXml(sWindow), [sWindow](tBool sOk, const tString& sSaved) {
            if (!sOk) {
                return;
            }
            DesignState().m_FileName = sSaved;
            ShowStatus(sWindow, "Saved " + sSaved);
        });
    }

    // An empty page with the CSS a document starts with. The file name is forgotten, so Save
    // does not write over the previous document.
    void NewDocument(tWindow* sWindow) {
        if (!DesignNew(sWindow)) {
            return;
        }
        DesignState().m_FileName = "";
        ShowStatus(sWindow, "New design");
    }

    void OpenDocument(tWindow* sWindow) {
        OpenFileDialog("Open a design", kDesignExtension, [sWindow](tBool sOk, const tString& sOpened, const tString& sContent) {
            if (!sOk) {
                return;
            }
            tString wCssError;
            if (!DesignFromXml(sWindow, sContent, &wCssError)) {
                ShowStatus(sWindow, "Cannot read " + sOpened);
                return;
            }
            DesignState().m_FileName = sOpened;
            ShowStatus(sWindow, "Opened " + sOpened + ((wCssError == "") ? "" : " (its CSS is not valid, see Styles)"));
        });
    }

    tBool HasCommand(skui::ModifierKey sMod) {
        return (static_cast<tInt>(sMod) & static_cast<tInt>(skui::ModifierKey::kCommand)) != 0;
    }

    void RunShortcut(tWindow* sWindow, tChar sLetter) {
        if (sLetter == 's') {
            SaveDocument(sWindow);
        } else if (sLetter == 'o') {
            OpenDocument(sWindow);
        } else if (sLetter == 'n') {
            NewDocument(sWindow);
        }
    }

} // namespace

    void ConnectFileCommands(tWindow* sWindow) {
        tWidget* wRoot = (sWindow == nullptr) ? nullptr : sWindow->Root();
        if (wRoot == nullptr) {
            return;
        }
        // skui::Key has no S, O or N, so these shortcuts come from the character.
        // Command shortcuts reach the root before a focused field.
        wRoot->Char.Connect([](tWidget* sWidget, SkUnichar sChar, skui::ModifierKey sMod, tBool* sHandled) {
            tChar wLetter = static_cast<tChar>(sChar | 0x20);
            if (!HasCommand(sMod) || ((wLetter != 's') && (wLetter != 'o') && (wLetter != 'n')) || (sChar > 0x7F)) {
                return;
            }
            if (sHandled != nullptr) {
                *sHandled = true;
            }
            RunShortcut((sWidget == nullptr) ? nullptr : sWidget->Window(), wLetter);
        });
        tButton* wNew = sWindow->FindWidget<tButton>("New");
        if (wNew != nullptr) {
            wNew->Clicked.Connect([sWindow](tButton*) { NewDocument(sWindow); });
        }
        tButton* wOpen = sWindow->FindWidget<tButton>("Open");
        if (wOpen != nullptr) {
            wOpen->Clicked.Connect([sWindow](tButton*) { OpenDocument(sWindow); });
        }
        tButton* wSave = sWindow->FindWidget<tButton>("Save");
        if (wSave != nullptr) {
            wSave->Clicked.Connect([sWindow](tButton*) { SaveDocument(sWindow); });
        }
        // The shell File menu, drawn or system, uses the same actions as the buttons.
        tButton* wFile = sWindow->FindWidget<tButton>("MenuFile");
        if (wFile != nullptr) {
            wFile->MenuItemActivated.Connect([sWindow](tButton*, tMenuItem* sItem) {
                if (sItem == nullptr) {
                    return;
                }
                if (sItem->Label() == "New") {
                    NewDocument(sWindow);
                } else if (sItem->Label() == "Open") {
                    OpenDocument(sWindow);
                } else if (sItem->Label() == "Save") {
                    SaveDocument(sWindow);
                }
            });
        }
#if defined(_WIN32) || defined(__APPLE__)
        tWidget* wBar = sWindow->FindWidget<tWidget>("MenuBar");
#if defined(_WIN32)
        InstallWindowsMenuBar(wBar);
#elif defined(__APPLE__)
        InstallMacMenuBar(wBar);
#endif
        if (wBar != nullptr) {
            wBar->Visible(false);
            if (wBar->Parent() != nullptr) {
                wBar->Parent()->ApplyFormat();
            }
        }
#endif
    }

}
