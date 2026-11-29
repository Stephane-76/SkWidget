//=============================================================================
// SkDesignStyle.cpp
//=============================================================================
#include "../include/SkDesignStyle.hpp"
#include "../include/SkDesignDrop.hpp"
#include "../include/SkDesignMain.hpp"
#include "../include/SkDesignPages.hpp"
#include "../include/SkDesignRules.hpp"
#include "../include/SkDesignUndo.hpp"

#include <SkButton.hpp>
#include <SkFile.hpp>
#include <SkLabel.hpp>
#include <SkLemonFormatInterface.hpp>
#include <SkTextEditor.hpp>
#include <SkToggleButton.hpp>
#include <SkUtf.hpp>

using namespace SkRoot;
using namespace SkFormat;

namespace SkUI {

namespace {

    // Height of the Styles panel when it is shown.
    const tChar* const kPaneHeight = "240px";

    tBool HasCommand(skui::ModifierKey sMod) {
        return (static_cast<tInt>(sMod) & static_cast<tInt>(skui::ModifierKey::kCommand)) != 0;
    }

    tTextEditor* StyleEditor(tWindow* sWindow) {
        return (sWindow == nullptr) ? nullptr : sWindow->FindWidget<tTextEditor>("StyleEditor");
    }

    // CSS last compiled with success. Apply records the step from this text to the editor.
    tString& AppliedCss() {
        static tString sApplied;
        return sApplied;
    }

    tBool IsBlank(const tString& sText) {
        for (tChar wChar : sText) {
            if ((wChar != ' ') && (wChar != '\t') && (wChar != '\n') && (wChar != '\r')) {
                return false;
            }
        }
        return true;
    }

    // Prefix of the rules of the design. A widget inside Design looks up ".d_warning" for
    // the class "warning", so the CSS of the design never reaches the designer itself.
    const tChar* const kDesignScope = "d_";

    // The id of the root of an application, and the id of the widget that stands for it.
    const tChar* const kRootId = "Root";
    const tChar* const kDesignPageId = "Design";

    tBool IsIdentChar(tChar sChar) {
        return ((sChar >= 'a') && (sChar <= 'z')) || ((sChar >= 'A') && (sChar <= 'Z'))
            || ((sChar >= '0') && (sChar <= '9')) || (sChar == '_') || (sChar == '-');
    }

    // Copies a /* */ comment or a quoted string starting at sIndex. Returns the index after it.
    size_t CopyQuoted(const tString& sText, size_t sIndex, tString& sOut) {
        size_t wEnd;
        if ((sText[sIndex] == '/') && (sIndex + 1 < sText.size()) && (sText[sIndex + 1] == '*')) {
            wEnd = sText.find("*/", sIndex + 2);
            wEnd = (wEnd == tString::npos) ? sText.size() : wEnd + 2;
        } else {
            tChar wQuote = sText[sIndex];
            wEnd = sIndex + 1;
            while ((wEnd < sText.size()) && (sText[wEnd] != wQuote) && (sText[wEnd] != '\n')) {
                wEnd += (sText[wEnd] == '\\') ? 2 : 1;
            }
            wEnd = (wEnd < sText.size()) ? wEnd + 1 : sText.size();
        }
        sOut.append(sText, sIndex, wEnd - sIndex);
        return wEnd;
    }

    // Puts the scope in front of the class and the id of every selector, so a rule only
    // reaches the widgets of the design. The first ".name" of a selector is the class: the
    // next ones are items (".list.item") and keep their name. Pseudo classes, the bodies
    // between braces, strings and comments are copied as they are. Line ends do not move,
    // so the line of a syntax error stays the line of the user's text.
    tString ScopeSelectors(const tString& sCss, const tString& sScope) {
        tString wOut;
        tInt wDepth = 0;
        tBool wAtRule = false;
        tBool wFirstClass = true;
        size_t wIndex = 0;
        while (wIndex < sCss.size()) {
            tChar wChar = sCss[wIndex];
            if ((wChar == '"') || (wChar == '\'') || ((wChar == '/') && (wIndex + 1 < sCss.size()) && (sCss[wIndex + 1] == '*'))) {
                wIndex = CopyQuoted(sCss, wIndex, wOut);
                continue;
            }
            if (wChar == '{') {
                wDepth++;
            } else if (wChar == '}') {
                wDepth = (wDepth > 0) ? wDepth - 1 : 0;
                if (wDepth == 0) {
                    wAtRule = false;
                    wFirstClass = true;
                }
            }
            if (wDepth > 0) {
                wOut += wChar;
                wIndex++;
                continue;
            }
            if (wChar == '@') {
                wAtRule = true;
            } else if ((wChar == ';') && wAtRule) {
                // An at-rule without a block ends here.
                wAtRule = false;
            }
            tBool wNextIdent = (wIndex + 1 < sCss.size()) && IsIdentChar(sCss[wIndex + 1]);
            if (!wAtRule && wNextIdent && (wChar == '#')) {
                // "#Root" is the page of the final application. Here the page is the Design widget.
                size_t wEnd = wIndex + 1;
                while ((wEnd < sCss.size()) && IsIdentChar(sCss[wEnd])) {
                    wEnd++;
                }
                if (sCss.compare(wIndex + 1, wEnd - wIndex - 1, kRootId) == 0) {
                    wOut += tString("#") + kDesignPageId;
                    wFirstClass = false;
                    wIndex = wEnd;
                    continue;
                }
            }
            if (!wAtRule && wNextIdent && (wChar == '.' || wChar == '#')) {
                wOut += wChar;
                if (wChar == '#' || wFirstClass) {
                    wOut += sScope;
                }
                wFirstClass = false;
                wIndex++;
                continue;
            }
            if ((wChar == ',') || (wChar == ' ') || (wChar == '\t') || (wChar == '\n') || (wChar == '\r') || (wChar == '>')) {
                wFirstClass = true;
            }
            wOut += wChar;
            wIndex++;
        }
        return wOut;
    }

    // Reads a text file of css/. Empty when it is missing.
    tBool LoadCssFile(const tString& sName, tString& sText, tString& sError) {
        tString wPath = tString(SK_DESIGNER_DIR) + "/css/" + sName;
        tFile wFile(wPath);
        if (!wFile.Exist()) {
            sError = "CSS not found " + wPath;
            return false;
        }
        sText = wFile.LoadString();
        return true;
    }

    // The CSS parser gives "Syntax error [line,col]->" followed by a dump of the
    // text. The status bar keeps the position.
    tString ShortError(tString sError) {
        size_t wDump = sError.find("->");
        if (wDump != tString::npos) {
            sError.erase(wDump);
        }
        return sError;
    }

    void ApplyAndReport(tWindow* sWindow, const tChar* sDone, tBool sRecordUndo) {
        if (sWindow == nullptr) {
            return;
        }
        tString wBefore = AppliedCss();
        tString wError;
        if (ApplyStyles(sWindow, wError)) {
            tString wAfter = DesignCssText(sWindow);
            if (sRecordUndo) {
                DesignCommitStyle(wBefore, wAfter);
            }
            AppliedCss() = wAfter;
            ShowStatus(sWindow, sDone);
        } else {
            // The window keeps the styles that worked.
            ShowStatus(sWindow, "CSS error: " + ShortError(wError) + " (styles unchanged)");
        }
    }

    tTextEditor* PageEditor(tWindow* sWindow) {
        return (sWindow == nullptr) ? nullptr : sWindow->FindWidget<tTextEditor>("PageStyleEditor");
    }

    // Index of the page whose text is in the Page editor, or -1 when it belongs to none.
    tInt& PageEditorSlot() {
        static tInt sSlot = -1;
        return sSlot;
    }

    tString PageEditorText(tTextEditor* sEditor) {
        tString wText;
        if (sEditor == nullptr) {
            return wText;
        }
        for (tChar wChar : Utf16ToUtf8(sEditor->Text())) {
            if (wChar != '\r') {
                wText += wChar;
            }
        }
        return wText;
    }

    // True while the Page view replaces the text view of the design.
    tBool PageMode(tWindow* sWindow) {
        tTextEditor* wPage = PageEditor(sWindow);
        return (wPage != nullptr) && wPage->Visible();
    }

    // Apply of the Page view: the text becomes the CSS of the shown page. On an error the
    // page keeps the CSS that compiled, and the text stays in the view so the user can correct it.
    void ApplyPageAndReport(tWindow* sWindow) {
        tTextEditor* wEditor = PageEditor(sWindow);
        if (wEditor == nullptr) {
            return;
        }
        tInt wIndex = DesignPageIndex();
        if ((wIndex < 0) || (wIndex >= DesignPageCount())) {
            return;
        }
        tString wText = PageEditorText(wEditor);
        SetDesignPageText(wIndex, wText);
        tString wBefore = DesignPageCss(wIndex);
        if (wText == wBefore) {
            ShowStatus(sWindow, "Styles of page " + DesignPageId(wIndex) + " applied");
            return;
        }
        SetDesignPageCss(wIndex, wText);
        tString wError;
        if (ApplyStyles(sWindow, wError)) {
            DesignCommitPageStyle(wBefore, wText);
            ShowStatus(sWindow, "Styles of page " + DesignPageId(wIndex) + " applied");
        } else {
            SetDesignPageCss(wIndex, wBefore);
            ShowStatus(sWindow, "CSS error: " + ShortError(wError) + " (styles unchanged)");
        }
    }

    // Command+R and the Apply button: they act on the view that is shown.
    void ApplyShownView(tWindow* sWindow) {
        if (PageMode(sWindow)) {
            ApplyPageAndReport(sWindow);
        } else {
            ApplyAndReport(sWindow, "Styles applied", true);
        }
    }

    // The Page toggle: the Page view replaces the text view and the rules view.
    void ShowPageMode(tWindow* sWindow, tBool sOn) {
        tTextEditor* wPage = PageEditor(sWindow);
        tTextEditor* wText = StyleEditor(sWindow);
        if ((wPage == nullptr) || (wText == nullptr)) {
            return;
        }
        tToggleButton* wRules = sWindow->FindWidget<tToggleButton>("StyleRulesMode");
        if (sOn && (wRules != nullptr) && wRules->Check()) {
            // Leaving the rules view shows the text view, hidden again below.
            wRules->Check(false);
        }
        tBool wRulesOn = (wRules != nullptr) && wRules->Check();
        wPage->Visible(sOn);
        wText->Visible(!sOn && !wRulesOn);
        ShowPageStyle(sWindow);
        // A view that was hidden when the window was laid out has no place yet.
        if (wPage->Parent() != nullptr) {
            wPage->Parent()->ApplyFormat();
        }
        if (sOn) {
            sWindow->Focus(wPage);
        } else if (!wRulesOn) {
            sWindow->Focus(wText);
        }
        sWindow->Invalidate();
    }

    // The panel takes room only while it is shown: the page gets the rest.
    void ShowStylePane(tWindow* sWindow, tBool sShow) {
        tWidget* wPane = (sWindow == nullptr) ? nullptr : sWindow->FindWidget<tWidget>("StylePane");
        tWidget* wSurface = (sWindow == nullptr) ? nullptr : sWindow->FindWidget<tWidget>("Surface");
        if ((wPane == nullptr) || (wSurface == nullptr)) {
            return;
        }
        wPane->Visible(sShow);
        wPane->SetPropertyText("height", sShow ? kPaneHeight : "0px");
        wSurface->ApplyFormat();
        if (sShow) {
            tTextEditor* wEditor = StyleEditor(sWindow);
            if (wEditor != nullptr) {
                sWindow->Focus(wEditor);
            }
        }
        sWindow->Invalidate();
    }

} // namespace

    tBool ApplyStyles(tWindow* sWindow, tString& sError) {
        tString wApp;
        if (!LoadCssFile("app.css", wApp, sError)) {
            return false;
        }
        // app.css is the designer only. The page is the CSS of the document and of the
        // shown page. design.css is not a source: a property the document does not set stays unset.
        tVectorString wSources = { wApp };
        if (HasDesignCss(sWindow)) {
            wSources.push_back(ScopeSelectors(DesignCssText(sWindow), kDesignScope));
        }
        // The CSS of the shown page comes last: it overlays the CSS of the design.
        // Every source is compiled alone, so the custom properties (--name) of the design are
        // put in front of the page CSS, on its first line: the page sees them like a screen of
        // an application sees the shared style, and may override them.
        tString wPageCss = DesignPageCss();
        if (!IsBlank(wPageCss)) {
            tString wShared = tLemonFormatInterface::CustomPropertiesBlock(DesignCssText(sWindow).c_str());
            wSources.push_back(wShared + ScopeSelectors(wPageCss, kDesignScope));
        }
        return sWindow->ReloadStyles(wSources, sError);
    }

    tString DefaultDesignCss() {
        // The look of the page of a new document. Literal colors: the CSS of a design is
        // written to the file and does not see the variables of app.css.
        return "#Root {\n"
               "    background-color: #F4F7FB;\n"
               "    color: #1A1A1A;\n"
               "    font-family: \"Arial\";\n"
               "    font-size: 14pt;\n"
               "}\n";
    }

    tString DesignCssText(tWindow* sWindow) {
        tTextEditor* wEditor = StyleEditor(sWindow);
        if (wEditor == nullptr) {
            return tString();
        }
        tString wText = Utf16ToUtf8(wEditor->Text());
        tString wOut;
        for (tChar wChar : wText) {
            if (wChar != '\r') {
                wOut += wChar;
            }
        }
        return wOut;
    }

    tBool HasDesignCss(tWindow* sWindow) {
        return !IsBlank(DesignCssText(sWindow));
    }

    tBool SetDesignCss(tWindow* sWindow, const tString& sCss, tString& sError) {
        tTextEditor* wEditor = StyleEditor(sWindow);
        if (wEditor != nullptr) {
            wEditor->Text(Utf8ToUtf16(sCss));
        }
        // The rule view shows the text that was just put in.
        RefreshRuleEditor(sWindow);
        if (!ApplyStyles(sWindow, sError)) {
            return false;
        }
        AppliedCss() = DesignCssText(sWindow);
        return true;
    }

    void CommitDesignCss(tWindow* sWindow, const tString& sCss) {
        tTextEditor* wEditor = StyleEditor(sWindow);
        if (wEditor != nullptr) {
            wEditor->Text(Utf8ToUtf16(sCss));
        }
        ApplyAndReport(sWindow, "Styles applied", false);
    }

    void StageDesignCss(tWindow* sWindow, const tString& sCss) {
        tTextEditor* wEditor = StyleEditor(sWindow);
        if (wEditor != nullptr) {
            wEditor->Text(Utf8ToUtf16(sCss));
        }
        // AppliedCss() is left alone: Apply records the step from it to this text.
        ShowStatus(sWindow, "Styles changed, press Apply");
    }

    void CapturePageDraft(tWindow* sWindow) {
        if (PageEditorSlot() != DesignPageIndex()) {
            return;
        }
        tTextEditor* wPage = PageEditor(sWindow);
        if ((wPage == nullptr) || (DesignPageCount() == 0)) {
            return;
        }
        SetDesignPageText(DesignPageIndex(), PageEditorText(wPage));
    }

    void ShowPageStyle(tWindow* sWindow, tBool sCapture) {
        tTextEditor* wPage = PageEditor(sWindow);
        if (wPage == nullptr) {
            return;
        }
        if (sCapture) {
            CapturePageDraft(sWindow);
        }
        if (DesignPageCount() > 0) {
            // Same text: leave the caret where the user left it.
            tString wText = DesignPageText(DesignPageIndex());
            if (PageEditorText(wPage) != wText) {
                wPage->Text(Utf8ToUtf16(wText));
            }
            PageEditorSlot() = DesignPageIndex();
        }
        // The title says which text is under the editor.
        tLabel* wTitle = sWindow->FindWidget<tLabel>("StyleTitle");
        if (wTitle != nullptr) {
            wTitle->Text(wPage->Visible() ? ("Styles of the page " + DesignPageId(DesignPageIndex()) + " only (Command+R)")
                                          : tString("Styles of the design (Command+R)"));
        }
    }

    void RevealPageStyle(tWindow* sWindow) {
        if (sWindow == nullptr) {
            return;
        }
        tToggleButton* wStyles = sWindow->FindWidget<tToggleButton>("Styles");
        if ((wStyles != nullptr) && !wStyles->Check()) {
            wStyles->Check(true);
        }
        tToggleButton* wRules = sWindow->FindWidget<tToggleButton>("StyleRulesMode");
        if ((wRules != nullptr) && wRules->Check()) {
            wRules->Check(false);
        }
        tToggleButton* wPage = sWindow->FindWidget<tToggleButton>("StylePageMode");
        if ((wPage != nullptr) && !wPage->Check()) {
            wPage->Check(true);
        } else {
            tTextEditor* wEditor = PageEditor(sWindow);
            if (wEditor != nullptr) {
                sWindow->Focus(wEditor);
            }
        }
    }

    void ReleasePageEditor() {
        PageEditorSlot() = -1;
    }

    void NoteDesignPageRemoved(tInt sIndex) {
        if (PageEditorSlot() > sIndex) {
            PageEditorSlot()--;
        } else if (PageEditorSlot() == sIndex) {
            PageEditorSlot() = -1;
        }
    }

    tBool FocusInStylePane(tWindow* sWindow) {
        tWidget* wPane = (sWindow == nullptr) ? nullptr : sWindow->FindWidget<tWidget>("StylePane");
        tWidget* wFocus = (sWindow == nullptr) ? nullptr : sWindow->Focus();
        return (wPane != nullptr) && (wFocus != nullptr) && WidgetInside(wPane, wFocus);
    }

    void ConnectStyleCommands(tWindow* sWindow) {
        tWidget* wRoot = (sWindow == nullptr) ? nullptr : sWindow->Root();
        if (wRoot == nullptr) {
            return;
        }
        // skui::Key has no R: the shortcut comes from the character, like Command+S.
        wRoot->Char.Connect([](tWidget* sWidget, SkUnichar sChar, skui::ModifierKey sMod, tBool* sHandled) {
            if (!HasCommand(sMod) || (sChar > 0x7F) || ((static_cast<tChar>(sChar) | 0x20) != 'r')) {
                return;
            }
            if (sHandled != nullptr) {
                *sHandled = true;
            }
            ApplyShownView((sWidget == nullptr) ? nullptr : sWidget->Window());
        });
        tButton* wApply = sWindow->FindWidget<tButton>("StyleApply");
        if (wApply != nullptr) {
            wApply->Clicked.Connect([sWindow](tButton*) { ApplyShownView(sWindow); });
        }
        tTextEditor* wPageEditor = PageEditor(sWindow);
        if (wPageEditor != nullptr) {
            wPageEditor->Visible(false);
        }
        tToggleButton* wPageMode = sWindow->FindWidget<tToggleButton>("StylePageMode");
        if (wPageMode != nullptr) {
            wPageMode->Changed.Connect([sWindow](tToggleButton*, tBool sOn) { ShowPageMode(sWindow, sOn); });
        }
        // The rules view and the Page view share the area: showing the rules ends the Page view.
        tToggleButton* wRulesMode = sWindow->FindWidget<tToggleButton>("StyleRulesMode");
        if (wRulesMode != nullptr) {
            wRulesMode->Changed.Connect([wPageMode](tToggleButton*, tBool sOn) {
                if (sOn && (wPageMode != nullptr) && wPageMode->Check()) {
                    wPageMode->Check(false);
                }
            });
        }
        tToggleButton* wToggle = sWindow->FindWidget<tToggleButton>("Styles");
        if (wToggle != nullptr) {
            wToggle->Changed.Connect([sWindow](tToggleButton*, tBool sOn) { ShowStylePane(sWindow, sOn); });
        }
        // The widgets under Design read their rules with the scope. Design itself keeps the
        // rules of app.css (the frame of the page).
        tWidget* wDesign = sWindow->FindWidget<tWidget>("Design");
        if (wDesign != nullptr) {
            wDesign->ChildStyleScope(kDesignScope);
            wDesign->ApplyFormat();
        }
        ShowStylePane(sWindow, false);
    }

}
