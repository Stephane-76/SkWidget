//=============================================================================
// SkDesignPages.cpp
//=============================================================================
#include "../include/SkDesignPages.hpp"
#include "../include/SkDesignMain.hpp"
#include "../include/SkDesignState.hpp"
#include "../include/SkDesignStyle.hpp"
#include "../include/SkDesignUndo.hpp"
#include "../include/SkDesignXml.hpp"

#include <SkButton.hpp>
#include <SkListBox.hpp>
#include <SkTextEditor.hpp>
#include <SkUtf.hpp>

#include <vector>

using namespace SkRoot;
using namespace SkFormat;

namespace SkUI {

namespace {

    const tChar* const kDefaultPage = "Page1";

    struct tPage {
        tString m_Id;
        // Last text that compiled. ApplyStyles reads this. Empty when the text never compiled.
        tString m_Css;
        // Page editor, and the <style> written in the file. Typing updates this, not m_Css.
        tString m_Text;
        // Owns the widgets of the page while it is not shown. Never in the window tree, so
        // every widget of the page keeps a parent and an undo record never mistakes it for
        // a widget that left the page.
        tWidget* m_Holder = nullptr;
        // The undo history while the page is not shown. The shown page uses the live one.
        SkRoot::tUndoRedoContainer* m_History = nullptr;
    };

    std::vector<tPage*>& Pages() {
        static std::vector<tPage*> sPages;
        return sPages;
    }

    tInt& Current() {
        static tInt sCurrent = 0;
        return sCurrent;
    }

    // True while the list is rebuilt from the code: its signal is not a click.
    tBool& Syncing() {
        static tBool sSyncing = false;
        return sSyncing;
    }

    tWidget* NewHolder() {
        tUnitCss wZero(0, tUnitMetrics::pixels);
        return new tWidget("", tDisplay::Client, wZero, wZero, wZero, wZero, false);
    }

    tWidget* DesignOf(tWindow* sWindow) {
        return (sWindow == nullptr) ? nullptr : sWindow->FindWidget<tWidget>("Design");
    }

    tBool IsIdentChar(tChar sChar) {
        return ((sChar >= 'a') && (sChar <= 'z')) || ((sChar >= 'A') && (sChar <= 'Z'))
            || ((sChar >= '0') && (sChar <= '9')) || (sChar == '_') || (sChar == '-');
    }

    // An id is written in an attribute and read as a CSS name: letters, digits, "_" and "-".
    tBool ValidId(const tString& sId) {
        if (sId.empty()) {
            return false;
        }
        for (tChar wChar : sId) {
            if (!IsIdentChar(wChar)) {
                return false;
            }
        }
        return true;
    }

    tInt IndexOfId(const tString& sId) {
        for (size_t wIndex = 0; wIndex < Pages().size(); wIndex++) {
            if (Pages()[wIndex]->m_Id == sId) {
                return static_cast<tInt>(wIndex);
            }
        }
        return -1;
    }

    tString FreeId() {
        for (tInt wNumber = 1;; wNumber++) {
            tString wId = "Page" + std::to_string(wNumber);
            if (IndexOfId(wId) < 0) {
                return wId;
            }
        }
    }

    // Moves every child of sFrom to sTo, in order. The window forgets the focus, the hover
    // and the timers of the widgets that leave.
    void MoveChildren(tWindow* sWindow, tWidget* sFrom, tWidget* sTo) {
        while (sFrom->ChildrenCount() > 0) {
            tWidget* wChild = sFrom->ChildrenAt(0);
            sWindow->DetachWidget(wChild);
            sFrom->DeleteChildren(wChild);
            sTo->AddChildren(wChild);
        }
    }

    // Deletes the history of a page that is not shown, then its widgets.
    void FreePage(tPage* sPage) {
        delete sPage->m_History;
        sPage->m_History = nullptr;
        delete sPage->m_Holder;
        sPage->m_Holder = nullptr;
        delete sPage;
    }

    tListBox* List(tWindow* sWindow) {
        return (sWindow == nullptr) ? nullptr : sWindow->FindWidget<tListBox>("PageList");
    }

    void ShowName(tWindow* sWindow) {
        tTextEditor* wName = (sWindow == nullptr) ? nullptr : sWindow->FindWidget<tTextEditor>("PageName");
        if (wName != nullptr) {
            wName->Text(Utf8ToUtf16(DesignPageId(Current())));
        }
        // The Page view of the Styles panel follows the shown page.
        ShowPageStyle(sWindow);
    }

    // The list shows the pages. Not to be called from a handler of the list itself.
    void SyncList(tWindow* sWindow) {
        tListBox* wList = List(sWindow);
        if (wList == nullptr) {
            return;
        }
        Syncing() = true;
        wList->ClearItems();
        for (tPage* wPage : Pages()) {
            wList->AddItem(wPage->m_Id, nullptr);
        }
        wList->SelectIndex(Current());
        Syncing() = false;
        ShowName(sWindow);
        wList->Invalidate();
    }

    // The part of a compiler error that fits the status bar.
    tString CssErrorLine(const tString& sError) {
        return sError.substr(0, sError.find("->"));
    }

    // Puts the widgets and the history back on the page that was shown.
    void RestorePage(tWindow* sWindow, tWidget* sDesign, tPage* sOld, tPage* sNew, tInt sOldIndex) {
        MoveChildren(sWindow, sDesign, sNew->m_Holder);
        sNew->m_History = ExchangeDesignHistory(sOld->m_History);
        sOld->m_History = nullptr;
        MoveChildren(sWindow, sOld->m_Holder, sDesign);
        Current() = sOldIndex;
    }

} // namespace

    const tChar* DesignDefaultPageId() { return kDefaultPage; }

    tInt DesignPageCount() { return static_cast<tInt>(Pages().size()); }
    tInt DesignPageIndex() { return Current(); }

    tString DesignPageId(tInt sIndex) {
        if ((sIndex < 0) || (sIndex >= DesignPageCount())) {
            return tString();
        }
        return Pages()[static_cast<size_t>(sIndex)]->m_Id;
    }

    tString DesignPageCss() { return DesignPageCss(Current()); }

    tString DesignPageCss(tInt sIndex) {
        if ((sIndex < 0) || (sIndex >= DesignPageCount())) {
            return tString();
        }
        return Pages()[static_cast<size_t>(sIndex)]->m_Css;
    }

    void SetDesignPageCss(tInt sIndex, const tString& sCss) {
        if ((sIndex >= 0) && (sIndex < DesignPageCount())) {
            Pages()[static_cast<size_t>(sIndex)]->m_Css = sCss;
        }
    }

    tString DesignPageText(tInt sIndex) {
        if ((sIndex < 0) || (sIndex >= DesignPageCount())) {
            return tString();
        }
        return Pages()[static_cast<size_t>(sIndex)]->m_Text;
    }

    void SetDesignPageText(tInt sIndex, const tString& sText) {
        if ((sIndex >= 0) && (sIndex < DesignPageCount())) {
            Pages()[static_cast<size_t>(sIndex)]->m_Text = sText;
        }
    }

    tWidget* DesignPageRoot(tWindow* sWindow, tInt sIndex) {
        if ((sIndex < 0) || (sIndex >= DesignPageCount())) {
            return nullptr;
        }
        if (sIndex == Current()) {
            return DesignOf(sWindow);
        }
        return Pages()[static_cast<size_t>(sIndex)]->m_Holder;
    }

    tBool DesignPageSelect(tWindow* sWindow, tInt sIndex) {
        tWidget* wDesign = DesignOf(sWindow);
        if ((wDesign == nullptr) || (sIndex < 0) || (sIndex >= DesignPageCount())) {
            return false;
        }
        // The editor still shows the page that is current. Keep what was typed.
        CapturePageDraft(sWindow);
        if (sIndex == Current()) {
            return true;
        }
        // The selection points into the page that is about to leave.
        DesignSelect(sWindow, nullptr);
        tPage* wOld = Pages()[static_cast<size_t>(Current())];
        tPage* wNew = Pages()[static_cast<size_t>(sIndex)];
        tInt wOldIndex = Current();
        MoveChildren(sWindow, wDesign, wOld->m_Holder);
        // The live history goes with the page that leaves, the stored one becomes the live one.
        wOld->m_History = ExchangeDesignHistory(wNew->m_History);
        wNew->m_History = nullptr;
        MoveChildren(sWindow, wNew->m_Holder, wDesign);
        Current() = sIndex;
        tString wError;
        tBool wNeeded = !wOld->m_Css.empty() || !wNew->m_Css.empty();
        tBool wStyled = !wNeeded || ApplyStyles(sWindow, wError);
        if (!wStyled) {
            // Drop the sheet that failed and compile again, so this page is not painted
            // with the stylesheet of the page that was just left.
            tString wRejected = wNew->m_Css;
            wNew->m_Css.clear();
            tString wAgain;
            if (ApplyStyles(sWindow, wAgain)) {
                wDesign->ApplyFormat();
                sWindow->Invalidate();
                ShowName(sWindow);
                RevealPageStyle(sWindow);
                ShowStatus(sWindow, "CSS error in page " + wNew->m_Id + ": " + CssErrorLine(wError) + " (page shown without its styles)");
                RefreshDesignXml(sWindow);
                return true;
            }
            wNew->m_Css = wRejected;
            RestorePage(sWindow, wDesign, wOld, wNew, wOldIndex);
            wDesign->ApplyFormat();
            sWindow->Invalidate();
            ShowName(sWindow);
            ShowStatus(sWindow, "CSS error: " + CssErrorLine(wAgain) + " (page unchanged)");
            return false;
        }
        wDesign->ApplyFormat();
        sWindow->Invalidate();
        ShowName(sWindow);
        ShowStatus(sWindow, "Page " + wNew->m_Id);
        RefreshDesignXml(sWindow);
        return true;
    }

    tBool DesignPageAdd(tWindow* sWindow, const tString& sId) {
        if (DesignOf(sWindow) == nullptr) {
            return false;
        }
        tString wId = sId.empty() ? FreeId() : sId;
        if (!ValidId(wId) || (IndexOfId(wId) >= 0)) {
            return false;
        }
        tPage* wPage = new tPage();
        wPage->m_Id = wId;
        wPage->m_Holder = NewHolder();
        Pages().push_back(wPage);
        if (DesignPageSelect(sWindow, DesignPageCount() - 1)) {
            return true;
        }
        // The new page was never shown: the select put the previous page back.
        Pages().pop_back();
        FreePage(wPage);
        return false;
    }

    tBool DesignPageRemove(tWindow* sWindow, tInt sIndex) {
        if ((DesignOf(sWindow) == nullptr) || (sIndex < 0) || (sIndex >= DesignPageCount())) {
            return false;
        }
        if (DesignPageCount() == 1) {
            return false;
        }
        // The page that goes is never the shown one: move to its neighbor first.
        if (sIndex == Current()) {
            tInt wNext = (sIndex + 1 < DesignPageCount()) ? sIndex + 1 : sIndex - 1;
            if (!DesignPageSelect(sWindow, wNext)) {
                return false;
            }
        }
        tPage* wPage = Pages()[static_cast<size_t>(sIndex)];
        Pages().erase(Pages().begin() + sIndex);
        if (Current() > sIndex) {
            Current()--;
        }
        NoteDesignPageRemoved(sIndex);
        FreePage(wPage);
        RefreshDesignXml(sWindow);
        return true;
    }

    tBool DesignPageRename(tWindow* sWindow, tInt sIndex, const tString& sId) {
        if ((sIndex < 0) || (sIndex >= DesignPageCount()) || !ValidId(sId)) {
            return false;
        }
        tInt wOther = IndexOfId(sId);
        if ((wOther >= 0) && (wOther != sIndex)) {
            return false;
        }
        Pages()[static_cast<size_t>(sIndex)]->m_Id = sId;
        RefreshDesignXml(sWindow);
        return true;
    }

    void DesignPagesClear(tWindow* sWindow) {
        tWidget* wDesign = DesignOf(sWindow);
        // The editor is about to be filled from the new document. Do not copy it onto a page.
        ReleasePageEditor();
        DesignSelect(sWindow, nullptr);
        // Histories first: their records point at the widgets that are about to go.
        ReleaseDesignHistory();
        for (tPage* wPage : Pages()) {
            delete wPage->m_History;
            wPage->m_History = nullptr;
        }
        if (wDesign != nullptr) {
            while (wDesign->ChildrenCount() > 0) {
                tWidget* wChild = wDesign->ChildrenAt(0);
                sWindow->DetachWidget(wChild);
                wDesign->DeleteChildren(wChild);
                delete wChild;
            }
        }
        for (tPage* wPage : Pages()) {
            FreePage(wPage);
        }
        Pages().clear();
        Current() = 0;
    }

    tWidget* DesignPageAppend(tWindow* sWindow, const tString& sId, const tString& sCss) {
        tWidget* wDesign = DesignOf(sWindow);
        if (wDesign == nullptr) {
            return nullptr;
        }
        tPage* wPage = new tPage();
        wPage->m_Id = sId;
        wPage->m_Css = sCss;
        wPage->m_Text = sCss;
        wPage->m_Holder = NewHolder();
        Pages().push_back(wPage);
        // The first page is the one shown: its widgets go straight into Design.
        return (Pages().size() == 1) ? wDesign : wPage->m_Holder;
    }

    void DesignPagesFinish(tWindow* sWindow) {
        tWidget* wDesign = DesignOf(sWindow);
        if (wDesign != nullptr) {
            wDesign->ApplyFormat();
        }
        SyncList(sWindow);
        if (sWindow != nullptr) {
            sWindow->Invalidate();
        }
        RefreshDesignXml(sWindow);
    }

    void ReleaseDesignPages() {
        // The live history first. The window still owns the widgets of the shown page.
        ReleaseDesignHistory();
        for (tPage* wPage : Pages()) {
            delete wPage->m_History;
            wPage->m_History = nullptr;
        }
        for (tPage* wPage : Pages()) {
            FreePage(wPage);
        }
        Pages().clear();
        Current() = 0;
    }

    void ConnectPages(tWindow* sWindow) {
        tListBox* wList = List(sWindow);
        if (wList == nullptr) {
            return;
        }
        wList->ItemChanged.Connect([sWindow](tListBox* sList, tListBoxItem*) {
            if (Syncing()) {
                return;
            }
            if (!DesignPageSelect(sWindow, sList->SelectIndex())) {
                Syncing() = true;
                sList->SelectIndex(DesignPageIndex());
                Syncing() = false;
            }
        });
        tButton* wAdd = sWindow->FindWidget<tButton>("PageAdd");
        if (wAdd != nullptr) {
            wAdd->Clicked.Connect([sWindow](tButton*) {
                if (DesignPageAdd(sWindow)) {
                    SyncList(sWindow);
                }
            });
        }
        tButton* wDelete = sWindow->FindWidget<tButton>("PageDelete");
        if (wDelete != nullptr) {
            wDelete->Clicked.Connect([sWindow](tButton*) {
                if (DesignPageCount() <= 1) {
                    ShowStatus(sWindow, "A document keeps at least one page");
                    return;
                }
                tString wId = DesignPageId(DesignPageIndex());
                if (DesignPageRemove(sWindow, DesignPageIndex())) {
                    SyncList(sWindow);
                    ShowStatus(sWindow, "Removed page " + wId);
                }
            });
        }
        // Return renames the current page. Leaving the field puts the name back.
        tTextEditor* wName = sWindow->FindWidget<tTextEditor>("PageName");
        if (wName != nullptr) {
            wName->EditingFinished.Connect([sWindow](tTextEditor*) { ShowName(sWindow); });
            wName->Key.Connect([sWindow](tWidget* sWidget, skui::Key sKey, skui::InputState sState, skui::ModifierKey, tBool* sHandled) {
                tTextEditor* wField = dynamic_cast<tTextEditor*>(sWidget);
                if ((wField == nullptr) || (sState != skui::InputState::kDown)) {
                    return;
                }
                if (sKey == skui::Key::kEscape) {
                    ShowName(sWindow);
                    return;
                }
                if (sKey != skui::Key::kOK) {
                    return;
                }
                if (sHandled != nullptr) {
                    *sHandled = true;
                }
                tString wText = Utf16ToUtf8(wField->Text());
                if (DesignPageRename(sWindow, DesignPageIndex(), wText)) {
                    SyncList(sWindow);
                    ShowStatus(sWindow, "Page named " + wText);
                } else {
                    ShowStatus(sWindow, "A page name is unique and uses letters, digits, _ and -");
                    ShowName(sWindow);
                }
            });
        }
    }

}
