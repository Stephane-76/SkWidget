// Copyright 2019 Google LLC.
// Use of this source code is governed by a BSD-style license that can be found in the LICENSE file.

// Proof of principle of a text editor written with Skia & SkShaper.
// https://bugs.skia.org/9020

#include "../include/SkTextEditor.hpp"
#include "../include/SkWindow.hpp"
#include "../include/SkDelegateText.hpp"

#include <SkUtf.hpp>
#include <SkWordApi.hpp>
#include <SkWordXML.hpp>

namespace SkUI {

    tTextEditor::tTextEditor() : tWidget(), m_RenderWordProcess(nullptr), m_WordFormat(nullptr), m_Api(nullptr), m_FontLocked(false) {
        MouseCursor(tMouseCursor::Text);
    }

    tTextEditor::tTextEditor(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) : SkUI::tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable), m_RenderWordProcess(nullptr), m_WordFormat(nullptr), m_Api(nullptr), m_FontLocked(false) {
        MouseCursor(tMouseCursor::Text);
        m_WordFormat = tWordFormats::Instance()->Get("Arial", tUnitCss(14, tUnitMetrics::points), t_Color::Black, tFontStyle::normal, 400);

        m_RenderWordProcess = new tRenderWordProcess(&m_WordProcess,this);
        m_Api = new tkWordApi(&m_WordProcess, m_RenderWordProcess);
        m_RenderWordProcess->Api(m_Api);
        m_WordProcess.DefaultFormat(m_WordFormat);
        m_Focusable = true;

    }

    tTextEditor::~tTextEditor() {
        if (m_RenderWordProcess != nullptr) delete(m_RenderWordProcess);
        if (m_Api != nullptr) delete(m_Api);
        tWordFormats::Instance()->Delete(m_WordFormat);
    }

    tString tTextEditor::InternalClass() { return("editor"); }

    // One UTF-16 code unit, BMP only. The end-of-text marker is skipped.
    static void AppendUtf8(tString& sOut, t16Char sChar) {
        tInt wCode = tInt(sChar);
        if (wCode <= 0 || wCode == 0x1A) {
            return;
        }
        if (wCode <= 0x7F) {
            sOut.push_back(char(wCode));
        } else if (wCode <= 0x7FF) {
            sOut.push_back(char(0xC0 | (wCode >> 6)));
            sOut.push_back(char(0x80 | (wCode & 0x3F)));
        } else {
            sOut.push_back(char(0xE0 | (wCode >> 12)));
            sOut.push_back(char(0x80 | ((wCode >> 6) & 0x3F)));
            sOut.push_back(char(0x80 | (wCode & 0x3F)));
        }
    }

    void tTextEditor::IntrinsicText(SkScalar& sWidth, SkScalar& sHeight) {
        tDelegateText wText;
        if (m_DelegateCss.Format() != nullptr) {
            wText.SetFormat(m_DelegateCss.Format(), Zoom());
        }
        sWidth = 0;
        sHeight = wText.FontSize();
        tString wLine;
        auto wMeasure = [&]() {
            if (wLine.empty()) {
                return;
            }
            SkScalar wSize = 0;
            wText.GetTextRunAdvances(wLine, nullptr, wSize);
            if (wSize > sWidth) sWidth = wSize;
            if (wText.TextHeight() > sHeight) sHeight = wText.TextHeight();
            wLine.clear();
        };
        // m_Text stays empty. The characters live in the word processor.
        t16String wSource = Text();
        for (t16Char wChar : wSource) {
            if (wChar == t16Char('\n')) {
                wMeasure();
                continue;
            }
            AppendUtf8(wLine, wChar);
        }
        wMeasure();
    }

    // An XML attribute keeps "\n" and "/n" as two characters. The word engine
    // starts a new paragraph on a real newline.
    static tString NewlinesFromMarkup(const tString& sText) {
        tString wOut;
        wOut.reserve(sText.size());
        for (tSize wIndex = 0; wIndex < sText.size(); ++wIndex) {
            tChar wMark = sText[wIndex];
            if ((wIndex + 1 < sText.size()) && (sText[wIndex + 1] == 'n') &&
                ((wMark == '\\') || (wMark == '/'))) {
                wOut.push_back('\n');
                ++wIndex;
                continue;
            }
            wOut.push_back(wMark);
        }
        return wOut;
    }

    void tTextEditor::ReadXML(tXmlNode* sNode) {
        tWidget::ReadXML(sNode);
        // "multiline" is an input behavior (Return inserts a break). "wrap" is
        // a layout behavior (lines break at the edge). They are independent.
        AllowReturn(sNode->AttributeBool("multiline", false));
        // "tab" is an input behavior too: Tab inserts a tab character instead of
        // moving the focus to the next field.
        AllowTab(sNode->AttributeBool("tab", false));
        Wrap(sNode->AttributeBool("wrap", false));
        // Child <p> elements carry runs and their format. The text attribute
        // stays the plain path when the editor has no paragraph children.
        tParagraphVector wParagraphs;
        if (tWordXml::Read(sNode, wParagraphs, m_WordFormat)) {
            m_WordProcess.ReplaceParagraphs(wParagraphs);
        } else {
            Text(Utf8ToUtf16(NewlinesFromMarkup(sNode->AttributeString("text"))));
        }
    }

    void tTextEditor::Properties(vector<tPropertyDesc>& sList) {
        tWidget::Properties(sList);
        AddProperty(sList, "text", "Content", tPropertyKind::Text);
        AddProperty(sList, "multiline", "Content", tPropertyKind::Bool, "true|false");
        AddProperty(sList, "tab", "Content", tPropertyKind::Bool, "true|false");
        AddProperty(sList, "wrap", "Content", tPropertyKind::Bool, "true|false");
    }

    tBool tTextEditor::PropertyText(const tChar* sName, tString& sValue) {
        if (tWidget::PropertyText(sName, sValue)) {
            return true;
        }
        tString wName = (sName != nullptr) ? tString(sName) : tString();
        tBool wReturn = (m_RenderWordProcess != nullptr) && m_RenderWordProcess->AllowReturn();
        tBool wWrap = (m_RenderWordProcess != nullptr) && m_RenderWordProcess->Wrap();
        tBool wTab = (m_RenderWordProcess != nullptr) && m_RenderWordProcess->AllowTab();
        if (wName == "text") { sValue = Utf16ToUtf8(Text()); return true; }
        if (wName == "multiline") { sValue = wReturn ? "true" : "false"; return true; }
        if (wName == "tab") { sValue = wTab ? "true" : "false"; return true; }
        if (wName == "wrap") { sValue = wWrap ? "true" : "false"; return true; }
        return false;
    }

    tBool tTextEditor::SetPropertyText(const tChar* sName, const tString& sValue) {
        tString wName = (sName != nullptr) ? tString(sName) : tString();
        tBool wOn = (sValue == "true") || (sValue == "1");
        if (wName == "text") { Text(Utf8ToUtf16(sValue)); return true; }
        if (wName == "multiline") { AllowReturn(wOn); return true; }
        if (wName == "tab") { AllowTab(wOn); return true; }
        if (wName == "wrap") { Wrap(wOn); return true; }
        return tWidget::SetPropertyText(sName, sValue);
    }

    void tTextEditor::Text(t16String sText, tWordFormat* sWordFormat) {
        if (sWordFormat != nullptr) {
            m_WordProcess.Text(sWordFormat, sText);
        }  else {
            m_WordProcess.Text(m_WordFormat, sText);
        }
        if (m_RenderWordProcess != nullptr) {
            m_RenderWordProcess->InvalidateText();
            // The document caret was reset. Keep the window caret on it while this field is focused.
            if ((Window() != nullptr) && (Window()->Focus() == this)) {
                m_RenderWordProcess->ShowCursor();
            }
        }
    };
    t16String tTextEditor::Text() { return(m_WordProcess.Text()); };

    tkWordApi* tTextEditor::WordApi() { return(m_Api); }

    tBool tTextEditor::CaretPosition(tInt& sLine, tInt& sColumn) {
        tCursorWord wCaret = m_WordProcess.Cursor();
        if (!wCaret.Active() || (wCaret.m_Paragraph < 0) || (wCaret.m_Paragraph >= tInt(m_WordProcess.ParagraphCount()))) {
            return(false);
        }
        tParagraph* wParagraph = wCaret.Paragraph();
        if (wParagraph == nullptr) {
            return(false);
        }
        // The characters of the runs before the caret's run, then its place in that run.
        tInt wColumn = wCaret.m_Char;
        for (tCursorIndex wRun = 0; wRun < wCaret.m_Run; ++wRun) {
            tRun* wBefore = wParagraph->Run(static_cast<tSize>(wRun));
            if (wBefore != nullptr) {
                wColumn += tInt(wBefore->Size());
            }
        }
        sLine = wCaret.m_Paragraph + 1;
        sColumn = wColumn + 1;
        return(true);
    }

    void tTextEditor::AllowReturn(tBool sAllow) {
        if (m_RenderWordProcess != nullptr) {
            m_RenderWordProcess->AllowReturn(sAllow);
        }
    }

    void tTextEditor::AllowTab(tBool sAllow) {
        if (m_RenderWordProcess != nullptr) {
            m_RenderWordProcess->AllowTab(sAllow);
        }
    }

    tBool tTextEditor::AllowTab() {
        return (m_RenderWordProcess != nullptr) && m_RenderWordProcess->AllowTab();
    }

    void tTextEditor::Wrap(tBool sWrap) {
        if (m_RenderWordProcess != nullptr) {
            m_RenderWordProcess->Wrap(sWrap);
        }
    }

    void tTextEditor::ReplaceFormat(tString sName, tUnitCss sSize, SkColor sColor, tFontStyle sStyle, tInt sWeight, tBool sUnderline, tBool sStrike) {
        tWordFormat* wNext = tWordFormats::Instance()->Get(sName, sSize, sColor, sStyle, sWeight, sUnderline, sStrike);
        if (wNext == m_WordFormat) {
            tWordFormats::Instance()->Delete(wNext);
            return;
        }
        tWordFormat* wPrevious = m_WordFormat;
        if (wPrevious != nullptr) {
            for (tCursorIndex wParagraphIndex = 0; wParagraphIndex < m_WordProcess.ParagraphCount(); wParagraphIndex++) {
                tParagraph* wParagraph = m_WordProcess.Paragraph(wParagraphIndex);
                if (wParagraph == nullptr) {
                    continue;
                }
                for (tSize wRunIndex = 0; wRunIndex < wParagraph->Size(); wRunIndex++) {
                    tRun* wRun = wParagraph->Run(wRunIndex);
                    if ((wRun != nullptr) && (wRun->WordFormat() == wPrevious)) {
                        wRun->WordFormat(wNext);
                    }
                }
            }
        }
        m_WordFormat = wNext;
        m_WordProcess.DefaultFormat(wNext);
        if (wPrevious != nullptr) {
            tWordFormats::Instance()->Delete(wPrevious);
        }
        if (m_RenderWordProcess != nullptr) {
            m_RenderWordProcess->ClearParagrahRender();
            InvalidateSelf();
            // The window gives the focus, then applies the focus style. A new face
            // drops the layout the caret was placed on: place the caret again.
            if ((Window() != nullptr) && (Window()->Focus() == this)) {
                m_RenderWordProcess->ShowCursor();
            }
        }
    }

    void tTextEditor::ApplyEditorFont() {
        if (Window() == nullptr || Window()->FormatRoot() == nullptr) {
            return;
        }
        tString wName = "Arial";
        tUnitCss wSize(14, tUnitMetrics::points);
        SkColor wColor = t_Color::Black;
        tFontStyle wStyle = tFontStyle::normal;
        tInt wWeight = 400;
        tBool wUnderline = false;
        tBool wStrike = false;
        if (m_WordFormat != nullptr) {
            wName = m_WordFormat->FontName();
            wSize = m_WordFormat->FontSize();
            wColor = m_WordFormat->FontColor();
            wStyle = m_WordFormat->FontStyle();
            wWeight = m_WordFormat->Weight();
            wUnderline = m_WordFormat->Underline();
            wStrike = m_WordFormat->Strike();
        }

        tFormatCss* wFormat = m_DelegateCss.Format();
        if (wFormat != nullptr) {
            tFontCss* wFont = wFormat->Font(Window()->FormatRoot());
            if (wFont != nullptr) {
                // A toolbar choice keeps the face. CSS still supplies size and color.
                if (!m_FontLocked && (wFont->Name() != "")) {
                    wName = wFont->Name();
                }
                if (!wFont->Size().Empty()) {
                    wSize = wFont->Size();
                }
                if (!m_FontLocked && ((wFont->Style() == tFontStyle::italic) || (wFont->Style() == tFontStyle::oblique))) {
                    wStyle = wFont->Style();
                }
                if (!m_FontLocked && (wFont->Weight() != tFontWeight::notuse)) {
                    wWeight = wFont->CssWeight();
                }
            }
            if (!wFormat->Color().NotUse()) {
                wColor = wFormat->Color().Color();
            }
        }
        ReplaceFormat(wName, wSize, wColor, wStyle, wWeight, wUnderline, wStrike);
    }

    void tTextEditor::FontName(tString sName) {
        if (m_Api == nullptr) return;
        m_FontLocked = true;
        m_Api->FontName(sName);
    }

    tString tTextEditor::FontName() {
        if (m_Api != nullptr) return(m_Api->FontName());
        if (m_WordFormat == nullptr) return("Arial");
        return(m_WordFormat->FontName());
    }

    void tTextEditor::FontSize(tUnitCss sSize) {
        if (m_Api == nullptr) return;
        m_FontLocked = true;
        m_Api->FontSize(sSize);
    }

    tUnitCss tTextEditor::FontSize() {
        if (m_Api != nullptr) return(m_Api->FontSize());
        if (m_WordFormat == nullptr) return(tUnitCss(14, tUnitMetrics::points));
        return(m_WordFormat->FontSize());
    }

    void tTextEditor::Bold(tBool sBold) {
        if (m_Api == nullptr) return;
        m_FontLocked = true;
        m_Api->Bold(sBold);
    }

    tBool tTextEditor::Bold() {
        if (m_Api != nullptr) return(m_Api->Bold());
        return((m_WordFormat != nullptr) && (m_WordFormat->Weight() >= 600));
    }

    void tTextEditor::Italic(tBool sItalic) {
        if (m_Api == nullptr) return;
        m_FontLocked = true;
        m_Api->Italic(sItalic);
    }

    tBool tTextEditor::Italic() {
        if (m_Api != nullptr) return(m_Api->Italic());
        return((m_WordFormat != nullptr) && (m_WordFormat->FontStyle() == tFontStyle::italic));
    }

    void tTextEditor::Underline(tBool sUnderline) {
        if (m_Api == nullptr) return;
        m_FontLocked = true;
        m_Api->Underline(sUnderline);
    }

    tBool tTextEditor::Underline() {
        if (m_Api != nullptr) return(m_Api->Underline());
        return((m_WordFormat != nullptr) && m_WordFormat->Underline());
    }

    void tTextEditor::Strike(tBool sStrike) {
        if (m_Api == nullptr) return;
        m_FontLocked = true;
        m_Api->Strike(sStrike);
    }

    tBool tTextEditor::Strike() {
        if (m_Api != nullptr) return(m_Api->Strike());
        return((m_WordFormat != nullptr) && m_WordFormat->Strike());
    }

    void tTextEditor::Align(tTextAlign sAlign) {
        if (m_Api == nullptr) return;
        m_Api->Align(sAlign);
    }

    tTextAlign tTextEditor::Align() {
        if (m_Api != nullptr) return(m_Api->Align());
        return(tTextAlign::left);
    }

    void tTextEditor::ApplyFormat() {
        tWidget::ApplyFormat();
        ApplyEditorFont();
    }

    void tTextEditor::ApplyFormat(tString sKey, tBool sInvalidate) {
        tWidget::ApplyFormat(sKey, sInvalidate);
        ApplyEditorFont();
    }

    void tTextEditor::NotifyCaret() {
        CaretMoved.Emit(this);
    }

    void tTextEditor::onGetFocus() {
        m_RenderWordProcess->ShowCursor();
    }

    void tTextEditor::onLoseFocus() {
        m_RenderWordProcess->HideCursor();
        EditingFinished.Emit(this);
    }

    tBool tTextEditor::onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) {
        tWidget::onMouseDown(sX, sY, sKey);
        // Keep the drag on this editor, including when the pointer leaves it.
        Window()->Capture(this);
        tBool wOk = m_RenderWordProcess->onMouseDown(sX, sY, sKey);
        // While the button is held the timer scrolls the text when the pointer
        // rests above or below the editor (mouse events stop when it stands still).
        Window()->AddTimer(this, tDuration(0.05));
        NotifyCaret();
        return(wOk);
    }

    void tTextEditor::onTimer() {
        if ((m_RenderWordProcess == nullptr) || !m_RenderWordProcess->Dragging()) {
            // The button was released (or the mouse-up was lost): stop the timer.
            if (Window() != nullptr) {
                Window()->DeleteTimer(this);
            }
            return;
        }
        if (m_RenderWordProcess->AutoScrollDrag()) {
            NotifyCaret();
        }
    }

    tBool tTextEditor::onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) {
        tWidget::onMouseMove(sX, sY, sKey);
        tBool wOk = m_RenderWordProcess->onMouseMove(sX, sY, sKey);
        NotifyCaret();
        return(wOk);
    }

    tBool tTextEditor::onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) {
        tWidget::onMouseUp(sX, sY, sKey);
        tBool wOk = m_RenderWordProcess->onMouseUp(sX, sY, sKey);
        if (Window() != nullptr) {
            Window()->DeleteTimer(this);
        }
        NotifyCaret();
        return(wOk);
    }

    tBool tTextEditor::onMouseWheel(SkScalar sDelta, skui::ModifierKey sModifierKey) {
        (void)sModifierKey;
        if ((m_RenderWordProcess == nullptr) || (sDelta == 0)) return(false);
        // The text fits: let a parent scroller take the wheel.
        if (!m_RenderWordProcess->CanScrollVertical()) return(false);
        // A positive notch moves toward the start. The caret stays put.
        tInt wSteps = tInt(sDelta);
        if (wSteps == 0) wSteps = (sDelta > 0) ? 1 : -1;
        m_RenderWordProcess->ScrollView(-wSteps);
        return(true);
    }

    tBool tTextEditor::onMouseScroll(SkScalar sDeltaX, SkScalar sDeltaY, tBool sPixels, tScrollPhase sPhase, skui::ModifierKey sModifierKey) {
        (void)sDeltaX;
        (void)sModifierKey;
        if ((m_RenderWordProcess == nullptr) || !sPixels) return(false);
        if (!m_RenderWordProcess->CanScrollVertical()) return(false);
        // A phase with no travel still belongs to this editor.
        if ((sPhase == tScrollPhase::Began) || (sPhase == tScrollPhase::Ended) || (sPhase == tScrollPhase::MomentumEnded)) {
            return(true);
        }
        if (sDeltaY == 0) return(true);
        return(m_RenderWordProcess->ScrollPixels(sDeltaY));
    }

    tBool tTextEditor::onChar(SkUnichar sChar, skui::ModifierKey sModifierKey) {
        // Tab and Shift+Tab never come through here. Their key event decides:
        // onKey inserts the tab (AllowTab), or the window moves the focus.
        // Inserting here too would add the tab twice.
        if (sChar == '\t' || sChar == 0x19) return(true);
        tBool wOk = m_RenderWordProcess->onChar(sChar, sModifierKey);
        NotifyCaret();
        return(wOk);
    }

    tBool  tTextEditor::onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) {
        // With AllowTab the editor keeps Tab and Shift+Tab. Tab indents, Shift+Tab
        // removes one leading indent. Wrap does not change that: it only breaks
        // long lines. Without AllowTab, both keys move the focus.
        if ((sKey == skui::Key::kTab) && (m_RenderWordProcess != nullptr) && m_RenderWordProcess->AllowTab()) {
            tBool wShift = (static_cast<tInt>(sModifierKey) & static_cast<tInt>(skui::ModifierKey::kShift)) != 0;
            if (sState == skui::InputState::kDown) {
                if (wShift) {
                    m_RenderWordProcess->Outdent();
                } else {
                    m_RenderWordProcess->onChar(u'\t', sModifierKey);
                }
                NotifyCaret();
            }
            return true;
        }
        // Enter commits a single-line field. A multiline editor still inserts a break.
        if ((sState == skui::InputState::kDown) && (sKey == skui::Key::kOK) &&
            (m_RenderWordProcess != nullptr) && !m_RenderWordProcess->AllowReturn()) {
            EditingFinished.Emit(this);
            return true;
        }
        tBool wOk = m_RenderWordProcess->onKey(sKey, sState, sModifierKey);
        NotifyCaret();
        return(wOk);
    }


    void tTextEditor::onPaint(SkCanvas* sCanvas) {
        tWidget::onPaint(sCanvas);
        SkRect wLocalBounds = m_DelegateCss.PaddingRect();
        if (wLocalBounds.isEmpty()) return;

        SkRRect* wRRectClip = m_DelegateCss.Inner();
        sCanvas->clipRRect(*wRRectClip);
        // A background of our own covers the parent. Without one, the parent pixels stay:
        // clearing to white would hide them.
        tFormatCss* wFormat = m_DelegateCss.Format();
        if ((wFormat != nullptr) && !wFormat->BackgroundColor().NotUse()) {
            sCanvas->clear(BackGroundColor());
        }
        SkRect wLocalBouds=m_DelegateCss.PaddingRect();
        //wLocalBouds.inset(4, 4);

        SkPaint wPaint;
        wPaint.setAntiAlias(true);
        wPaint.setDither(true);
        wPaint.setStyle(SkPaint::kFill_Style);
        
        m_RenderWordProcess->Draw(wLocalBouds, sCanvas, &wPaint);

        //sCanvas->drawRect(wLocalBouds,wPaint);
    }

    tBool tTextEditor::onResize(SkScalar sWidth, SkScalar sHeight) {
        tBool wOk=tWidget::onResize(sWidth, sHeight);
        if (wOk) {
            // Apply Format for PaddingRect
            ApplyFormat();
            wOk = m_RenderWordProcess->onResize(sWidth, sHeight);
            InvalidateSelf();
        }
        return(wOk);
    };

}; // end of namsspace SkUI