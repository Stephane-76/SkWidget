//=============================================================================
// SkDesignEdit.cpp
// Edit commands: delete, undo and redo shortcuts, and the Run toggle.
//=============================================================================
#include "../include/SkDesignEdit.hpp"
#include "../include/SkDesignDrop.hpp"
#include "../include/SkDesignMain.hpp"
#include "../include/SkDesignPick.hpp"
#include "../include/SkDesignState.hpp"
#include "../include/SkDesignStyle.hpp"
#include "../include/SkDesignUndo.hpp"

#include <SkButton.hpp>
#include <SkLabel.hpp>
#include <SkToggleButton.hpp>
#include <SkWindow.hpp>

using namespace SkRoot;
using namespace SkFormat;

namespace SkUI {

namespace {

    // Takes the selected widget off the page. Undo puts it back at the same slot.
    // The page itself cannot be deleted.
    tBool DeleteSelected(tWindow* sWindow) {
        if (DesignState().m_Running || (sWindow == nullptr)) {
            return false;
        }
        tDesignPick* wPick = sWindow->FindWidget<tDesignPick>("DesignPick");
        tWidget* wDesign = sWindow->FindWidget<tWidget>("Design");
        tWidget* wSelected = (wPick == nullptr) ? nullptr : wPick->Selected();
        if ((wSelected == nullptr) || (wSelected == wDesign) || !WidgetInside(wDesign, wSelected)) {
            ShowStatus(sWindow, "Nothing to delete");
            return false;
        }
        tWidget* wParent = wSelected->Parent();
        tInt wIndex = ChildSlot(wParent, wSelected);
        if (wIndex < 0) {
            return false;
        }
        tString wId = wSelected->Id();
        tUndoDesignDelete* wUndo = new tUndoDesignDelete(wSelected, wParent, wIndex);
        if (!wUndo->Do()) {
            delete wUndo;
            return false;
        }
        DesignCommit(wUndo);
        ShowStatus(sWindow, "Deleted " + wId);
        return true;
    }

    void RunDesignShortcut(tWindow* sWindow, tBool sRedo) {
        if (sRedo) {
            SkRoot::tUndo* wRedo = DesignHistory()->LastRedo();
            tString wName = (wRedo == nullptr) ? tString() : wRedo->OperationName();
            if (DesignRedo() && (wName != "")) {
                ShowStatus(sWindow, "Redo " + wName);
            } else {
                ShowStatus(sWindow, "Nothing to redo");
            }
            return;
        }
        SkRoot::tUndo* wUndo = DesignHistory()->LastUndo();
        tString wName = (wUndo == nullptr) ? tString() : wUndo->OperationName();
        if (DesignUndo() && (wName != "")) {
            ShowStatus(sWindow, "Undo " + wName);
        } else {
            ShowStatus(sWindow, "Nothing to undo");
        }
    }

} // namespace

    // Command+Z undoes the last drop. Shift+Command+Z redoes it.
    // The key code covers QWERTY. The character covers AZERTY, where Z is not that key.
    void ConnectUndoKeys(tWindow* sWindow) {
        tWidget* wRoot = (sWindow == nullptr) ? nullptr : sWindow->Root();
        if (wRoot == nullptr) {
            return;
        }
        wRoot->Key.Connect([](tWidget* sWidget, skui::Key sKey, skui::InputState sState, skui::ModifierKey sMod, tBool* sHandled) {
            if ((sState != skui::InputState::kDown) || (sKey != skui::Key::kZ)) {
                return;
            }
            if ((static_cast<tInt>(sMod) & static_cast<tInt>(skui::ModifierKey::kCommand)) == 0) {
                return;
            }
            // In the Styles panel the editor undoes its own typing.
            if (FocusInStylePane((sWidget == nullptr) ? nullptr : sWidget->Window())) {
                return;
            }
            if (sHandled != nullptr) {
                *sHandled = true;
            }
            tBool wShift = (static_cast<tInt>(sMod) & static_cast<tInt>(skui::ModifierKey::kShift)) != 0;
            RunDesignShortcut((sWidget == nullptr) ? nullptr : sWidget->Window(), wShift);
        });
        wRoot->Char.Connect([](tWidget* sWidget, SkUnichar sChar, skui::ModifierKey sMod, tBool* sHandled) {
            if ((sChar != 'z') && (sChar != 'Z')) {
                return;
            }
            if ((static_cast<tInt>(sMod) & static_cast<tInt>(skui::ModifierKey::kCommand)) == 0) {
                return;
            }
            if (FocusInStylePane((sWidget == nullptr) ? nullptr : sWidget->Window())) {
                return;
            }
            if (sHandled != nullptr) {
                *sHandled = true;
            }
            tBool wShift = (static_cast<tInt>(sMod) & static_cast<tInt>(skui::ModifierKey::kShift)) != 0;
            RunDesignShortcut((sWidget == nullptr) ? nullptr : sWidget->Window(), wShift);
        });
        // Backspace or Delete removes the selection. In a property field the key edits the text.
        wRoot->Key.Connect([](tWidget* sWidget, skui::Key sKey, skui::InputState sState, skui::ModifierKey, tBool* sHandled) {
            if ((sState != skui::InputState::kDown) || ((sKey != skui::Key::kBack) && (sKey != skui::Key::kDelete))) {
                return;
            }
            tWindow* wWindow = (sWidget == nullptr) ? nullptr : sWidget->Window();
            if (wWindow == nullptr) {
                return;
            }
            tWidget* wFocus = wWindow->Focus();
            tWidget* wProperties = wWindow->FindWidget<tWidget>("Properties");
            // The in-place field sits on the page, not in the property pane. Its
            // editor deletes the character and then lets the key bubble, which
            // used to remove the widget and the field with it.
            if ((wFocus != nullptr) && (wFocus->Id() == "DesignTextEdit")) {
                return;
            }
            if (((wFocus != nullptr) && WidgetInside(wProperties, wFocus)) || FocusInStylePane(wWindow)) {
                return;
            }
            if (DeleteSelected(wWindow) && (sHandled != nullptr)) {
                *sHandled = true;
            }
        });
        tButton* wDelete = sWindow->FindWidget<tButton>("Delete");
        if (wDelete != nullptr) {
            wDelete->Clicked.Connect([sWindow](tButton*) { DeleteSelected(sWindow); });
        }
        tButton* wUndo = sWindow->FindWidget<tButton>("Undo");
        if (wUndo != nullptr) {
            wUndo->Clicked.Connect([sWindow](tButton*) { RunDesignShortcut(sWindow, false); });
        }
        tButton* wRedo = sWindow->FindWidget<tButton>("Redo");
        if (wRedo != nullptr) {
            wRedo->Clicked.Connect([sWindow](tButton*) { RunDesignShortcut(sWindow, true); });
        }
    }

    // Checked is run: the selection layer steps aside and the page receives clicks.
    void SetRunMode(tWindow* sWindow, tBool sRun) {
        DesignState().m_Running = sRun;
        tDesignPick* wPick = (sWindow == nullptr) ? nullptr : sWindow->FindWidget<tDesignPick>("DesignPick");
        if (wPick != nullptr) {
            wPick->Visible(!sRun);
        }
        tLabel* wHint = (sWindow == nullptr) ? nullptr : sWindow->FindWidget<tLabel>("SurfaceHint");
        if (wHint != nullptr) {
            wHint->Text(sRun ? "Run" : "The designed screen will appear here.");
        }
        if (sWindow != nullptr) {
            sWindow->Invalidate();
        }
        ShowStatus(sWindow, sRun ? "Run" : "Design");
    }

}
