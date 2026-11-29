//=============================================================================
// SkDesignPick.cpp
//=============================================================================
#include "../include/SkDesignPick.hpp"
#include "../include/SkDesignMain.hpp"
#include "../include/SkDesignDrop.hpp"
#include "../include/SkDesignInspector.hpp"
#include "../include/SkDesignState.hpp"
#include "../include/SkDesignUndo.hpp"
#include "../include/SkDesignXml.hpp"

#include <SkTextEditor.hpp>
#include <SkUtf.hpp>
#include <SkWindow.hpp>

#include <cmath>

using namespace SkRoot;
using namespace SkFormat;

namespace SkUI {

namespace {

    // A click on the page does not move the focus. A property field would keep the
    // keys, and Backspace would edit its text instead of deleting the selection.
    // This does what tWindow::Focus does for the widget that loses the focus.
    // The in-place field is an editor. Every ApplyFormat rebuilds its runs from
    // its own CSS, which inherits a dark color from the page. The face of the
    // widget being edited is put back after that rebuild.
    class tInplaceEditor : public tTextEditor {
    public:
        tInplaceEditor(tUnitCss sX, tUnitCss sY, tUnitCss sW, tUnitCss sH)
            : tTextEditor("DesignTextEdit", tDisplay::Absolute, sX, sY, sW, sH, true),
              m_Size(14, tUnitMetrics::points), m_Color(t_Color::Black), m_Style(tFontStyle::normal),
              m_Weight(400), m_Back(t_Color::White), m_Face(false), m_Cover(false) {}

        void Face(const tString& sName, tUnitCss sSize, tColor sColor, tFontStyle sStyle, tInt sWeight) {
            m_Name = sName;
            m_Size = sSize;
            m_Color = sColor;
            m_Style = sStyle;
            m_Weight = sWeight;
            m_Face = true;
            ReplaceFormat(m_Name, m_Size, m_Color, m_Style, m_Weight, false, false);
        }

        void Cover(tColor sBack) {
            m_Back = sBack;
            m_Cover = true;
            PaintCover();
        }

        void ApplyFormat() override {
            tTextEditor::ApplyFormat();
            Restore();
        }

        void ApplyFormat(tString sKey, tBool sInvalidate) override {
            tTextEditor::ApplyFormat(sKey, sInvalidate);
            Restore();
        }

    private:
        tString m_Name;
        tUnitCss m_Size;
        tColor m_Color;
        tFontStyle m_Style;
        tInt m_Weight;
        tColor m_Back;
        tBool m_Face;
        tBool m_Cover;

        void Restore() {
            if (m_Face) {
                ReplaceFormat(m_Name, m_Size, m_Color, m_Style, m_Weight, false, false);
            }
            PaintCover();
        }

        void PaintCover() {
            if (!m_Cover || (Format() == nullptr)) {
                return;
            }
            Format()->BackgroundColor().Color(m_Back);
            Format()->BackgroundColor().Opacity(1);
            Format()->BackgroundColor().NotUse(false);
        }
    };

    void ReleasePropertyFocus(tWindow* sWindow) {
        if (sWindow == nullptr) {
            return;
        }
        tWidget* wFocus = sWindow->Focus();
        if ((wFocus == nullptr) || !WidgetInside(sWindow->FindWidget<tWidget>("Properties"), wFocus)) {
            return;
        }
        sWindow->Focus(nullptr);
        for (tWidget* wAncestor = wFocus->Parent(); wAncestor != nullptr; wAncestor = wAncestor->Parent()) {
            wAncestor->onFocusWithin(false);
        }
        wFocus->onLoseFocus();
        wFocus->ApplyFormat(wFocus->RestingFormat());
    }

} // namespace

    tDesignPick::tDesignPick() : tWidget("DesignPick", tDisplay::Top,
        tUnitCss(0, tUnitMetrics::pixels), tUnitCss(0, tUnitMetrics::pixels),
        tUnitCss(100, tUnitMetrics::percent), tUnitCss(100, tUnitMetrics::percent), false),
        m_Selected(nullptr), m_Editor(nullptr), m_EditWidget(nullptr), m_ClickWidget(nullptr),
        m_Enter(false), m_Commit(false), m_Closing(false) {
        // .pick is position:absolute and covers Surface. The stroke is not a CSS class.
        SubClass("pick");
        Focusable(false);
        HitThrough(true);
    }

    void tDesignPick::ShowProperties(tWidget* sWidget) {
        RefreshProperties(Window(), sWidget);
    }

    tBool tDesignPick::HasTextProperty(tWidget* sWidget) {
        if ((sWidget == nullptr) || (sWidget == this) || (sWidget == m_Editor)) {
            return false;
        }
        std::vector<tPropertyDesc> wList;
        sWidget->Properties(wList);
        for (const tPropertyDesc& wDesc : wList) {
            if (tString(wDesc.m_Name) == "text") {
                return true;
            }
        }
        return false;
    }

    void tDesignPick::OpenTextEdit(tWidget* sWidget) {
        if ((sWidget == nullptr) || (Window() == nullptr) || DesignState().m_Running) {
            return;
        }
        tString wText;
        if (!sWidget->PropertyText("text", wText)) {
            return;
        }
        EndTextEdit(false);
        // Same pixel space as the selection frame. Dividing here would place the
        // field with CSS units; the layout multiplies by the zoom again.
        SkScalar wZoom = Zoom();
        if (wZoom < 0.01f) {
            wZoom = 1;
        }
        SkRect wLocal = sWidget->PaddingRect();
        if (wLocal.isEmpty()) {
            wLocal = SkRect::MakeWH(sWidget->Width(), sWidget->Height());
        }
        SkPoint wTop;
        SkPoint wBottom;
        sWidget->PointChildToGlobal(wLocal.fLeft, wLocal.fTop, wTop);
        sWidget->PointChildToGlobal(wLocal.fRight, wLocal.fBottom, wBottom);
        SkPoint wOrigin;
        PointChildToGlobal(0, 0, wOrigin);
        SkScalar wX = wTop.fX - wOrigin.fX;
        SkScalar wY = wTop.fY - wOrigin.fY;
        SkScalar wW = wBottom.fX - wTop.fX;
        SkScalar wH = wBottom.fY - wTop.fY;
        if (wW < 8 * wZoom) {
            wW = 8 * wZoom;
        }
        if (wH < 8 * wZoom) {
            wH = 8 * wZoom;
        }
        tInplaceEditor* wEditor = new tInplaceEditor(
            tUnitCss(wX / wZoom, tUnitMetrics::pixels), tUnitCss(wY / wZoom, tUnitMetrics::pixels),
            tUnitCss(wW / wZoom, tUnitMetrics::pixels), tUnitCss(wH / wZoom, tUnitMetrics::pixels));
        if (!AddChildren(wEditor)) {
            delete wEditor;
            return;
        }
        wEditor->Wrap(true);
        wEditor->AllowReturn(false);
        ApplyFormat();
        // Layout can leave a zero box when this layer has not been measured yet.
        // The caret and the glyphs both need a real size before the label is cleared.
        wEditor->Position(SkPoint::Make(wX, wY));
        if ((wEditor->Width() < 1) || (wEditor->Height() < 1)) {
            wEditor->onResize(wW, wH);
        }
        if ((wEditor->Width() < 1) || (wEditor->Height() < 1)) {
            DeleteChildren(wEditor);
            delete wEditor;
            return;
        }
        // Focus applies the focus rule and rebuilds the runs. Put the face back
        // afterwards, or the string and the caret disappear.
        auto wApplyFace = [wEditor, sWidget]() {
            tString wName = "Arial";
            tUnitCss wSize(14, tUnitMetrics::points);
            tColor wColor = t_Color::Black;
            tFontStyle wStyle = tFontStyle::normal;
            tInt wWeight = 400;
            tWindow* wWindow = wEditor->Window();
            tFormatRoot* wRoot = (wWindow == nullptr) ? nullptr : wWindow->FormatRoot();
            tFormatCss* wSource = sWidget->Format();
            if ((wSource != nullptr) && (wRoot != nullptr)) {
                tFontCss* wFrom = wSource->Font(wRoot);
                if (wFrom != nullptr) {
                    if (wFrom->Name() != "") {
                        wName = wFrom->Name();
                    }
                    if (!wFrom->Size().Empty()) {
                        wSize = wFrom->Size();
                    }
                    wStyle = wFrom->Style();
                    if (wFrom->CssWeight() > 0) {
                        wWeight = wFrom->CssWeight();
                    }
                }
                if (!wSource->Color().NotUse()) {
                    wColor = wSource->Color().Color();
                }
                tTextCss* wText = wSource->Text(wRoot);
                if ((wText != nullptr) && (wText->TextAlign() != tTextAlign::notuse) && (wText->TextAlign() != tTextAlign::none)) {
                    wEditor->Align(wText->TextAlign());
                }
            }
            // ApplyFormat on the field inherits the page color and would put it
            // back on the next resize. Face() is applied again after that.
            wEditor->Face(wName, wSize, wColor, wStyle, wWeight);
            // Cover the old glyphs. A transparent field would draw the string twice.
            // The border stays visible: the field only fills the padding box.
            tColor wBack = t_Color::White;
            for (tWidget* wAt = sWidget; wAt != nullptr; wAt = wAt->Parent()) {
                tFormatCss* wAtFormat = wAt->Format();
                if ((wAtFormat != nullptr) && !wAtFormat->BackgroundColor().NotUse()) {
                    wBack = wAtFormat->BackgroundColor().Color();
                    break;
                }
            }
            wEditor->Cover(wBack);
        };
        wApplyFace();
        wEditor->Text(Utf8ToUtf16(wText));
        wEditor->Key.Connect([this](tWidget*, skui::Key sKey, skui::InputState sState, skui::ModifierKey, tBool* sHandled) {
            if (sState != skui::InputState::kDown) {
                return;
            }
            if (sKey == skui::Key::kEscape) {
                if (sHandled != nullptr) {
                    *sHandled = true;
                }
                RequestClose(false);
            } else if (sKey == skui::Key::kOK) {
                m_Enter = true;
            }
        });
        wEditor->EditingFinished.Connect([this](tTextEditor*) {
            if (m_Closing) {
                return;
            }
            tBool wCommit = m_Enter;
            m_Enter = false;
            RequestClose(wCommit);
        });
        m_Editor = wEditor;
        m_EditWidget = sWidget;
        m_OldText = wText;
        m_OldMinWidth.clear();
        m_OldMinHeight.clear();
        m_Enter = false;
        m_Commit = false;
        m_Closing = false;
        Window()->Focus(wEditor);
        wApplyFace();
        wEditor->Text(Utf8ToUtf16(wText));
        Invalidate();
    }

    void tDesignPick::RequestClose(tBool sCommit) {
        if ((m_Editor == nullptr) || m_Closing) {
            return;
        }
        m_Commit = sCommit;
        m_Closing = true;
        if (Window() != nullptr) {
            Window()->AddTimer(this, tDuration(0.01));
        }
    }

    void tDesignPick::CloseTextEdit() {
        tWidget* wWidget = m_EditWidget;
        tWidget* wEditor = m_Editor;
        tString wOld = m_OldText;
        tBool wCommit = m_Commit;
        m_Editor = nullptr;
        m_EditWidget = nullptr;
        m_OldText.clear();
        m_OldMinWidth.clear();
        m_OldMinHeight.clear();
        m_Enter = false;
        m_Commit = false;
        m_Closing = false;
        tString wNew = wOld;
        tTextEditor* wField = dynamic_cast<tTextEditor*>(wEditor);
        if (wCommit && (wField != nullptr)) {
            wNew = Utf16ToUtf8(wField->Text());
        }
        if (wWidget != nullptr) {
            // Emptying the text, then writing it back, laid the line out while the
            // box was still narrow. The scroll stayed on the last glyph, so a wide
            // field showed only that glyph. Write the text once, then rebuild the
            // lines at the real padding width. A size nudge is what makes onResize
            // run the rebuild; the size is put back before the next paint.
            wWidget->SetPropertyText("text", wNew);
            tTextEditor* wTarget = dynamic_cast<tTextEditor*>(wWidget);
            if (wTarget != nullptr) {
                SkScalar wWidth = wTarget->Width();
                SkScalar wHeight = wTarget->Height();
                wTarget->onResize(wWidth + 1, wHeight);
                wTarget->onResize(wWidth, wHeight);
            }
            if (Window() != nullptr) {
                Window()->Invalidate();
            }
        }
        if (wEditor != nullptr) {
            tWindow* wWindow = Window();
            if (wWindow != nullptr) {
                if (wWindow->Focus() == wEditor) {
                    wWindow->Focus(nullptr);
                }
                if (wWindow->Capture() == wEditor) {
                    wWindow->Capture(nullptr);
                }
                wWindow->DeleteTimer(this);
            }
            DeleteChildren(wEditor);
            delete wEditor;
        }
        if (wCommit && (wWidget != nullptr) && (wNew != wOld)) {
            DesignCommitProperty(wWidget, "text", wOld, wNew);
            RefreshProperties(Window(), wWidget);
        }
    }

    void tDesignPick::EndTextEdit(tBool sCommit) {
        if ((m_Editor == nullptr) || m_Closing) {
            return;
        }
        m_Commit = sCommit;
        m_Closing = true;
        CloseTextEdit();
    }

    void tDesignPick::onTimer() {
        if (Window() != nullptr) {
            Window()->DeleteTimer(this);
        }
        if (m_Editor != nullptr) {
            CloseTextEdit();
        }
    }

    void tDesignPick::Select(tWidget* sWidget) {
        if (sWidget == this) {
            sWidget = nullptr;
        }
        if ((m_Editor != nullptr) && (sWidget != m_EditWidget)) {
            EndTextEdit(false);
        }
        m_Selected = sWidget;
        ShowProperties(sWidget);
        if (sWidget == nullptr) {
            ShowStatus(Window(), "Drag a widget onto the page.");
        } else {
            ShowStatus(Window(), "Selected " + sWidget->Id());
        }
        InvalidateSelf();
        // A click on the page comes here. The tree and the box under it follow the same widget.
        SyncDesignTree(Window(), m_Selected);
        RefreshBoxModel(Window(), m_Selected);
    }

    tWidget* tDesignPick::Selected() {
        return m_Selected;
    }

    tBool tDesignPick::DelegateMouseEvent(SkScalar sX, SkScalar sY, skui::InputState sState, skui::ModifierKey sKey) {
        tWidget* wSurface = Parent();
        tWidget* wDesign = (wSurface == nullptr) ? nullptr : wSurface->Find("Design");
        if (wDesign == nullptr) {
            return false;
        }
        SkRect wPage = SkRect::MakeXYWH(wDesign->X() - X(), wDesign->Y() - Y(), wDesign->Width(), wDesign->Height());
        if (!wPage.contains(sX, sY)) {
            return false;
        }
        return tWidget::DelegateMouseEvent(sX, sY, sState, sKey);
    }

    tBool tDesignPick::onMouseDown(SkScalar sX, SkScalar sY, skui::ModifierKey) {
        // A press that missed the in-place editor drops what was typed.
        // A press on the editor itself never reaches here.
        if (m_Editor != nullptr) {
            EndTextEdit(false);
        }
        // Drop the uncommitted text, and take the keys back from a property field.
        RestorePropertyFields();
        ReleasePropertyFocus(Window());
        tWidget* wSurface = Parent();
        if (wSurface == nullptr) {
            return true;
        }
        tWidget* wDesign = wSurface->Find("Design");
        // HitThrough lets this test see the page under the layer.
        tWidget* wHit = wSurface->WidgetAt(sX + X(), sY + Y());
        tBool wOnDesign = false;
        for (tWidget* wWidget = wHit; wWidget != nullptr; wWidget = wWidget->Parent()) {
            if (wWidget == wDesign) {
                wOnDesign = true;
                break;
            }
        }
        if (!wOnDesign) {
            Select(nullptr);
            return true;
        }
        // The empty page is the Design widget. Select it, and do not climb to Surface.
        if (wHit == wDesign) {
            Select(wDesign);
            return true;
        }
        const std::chrono::steady_clock::time_point wNow = std::chrono::steady_clock::now();
        const tBool wDouble = (wHit == m_ClickWidget)
            && ((wNow - m_ClickTime) <= std::chrono::milliseconds(400));
        m_ClickWidget = wHit;
        m_ClickTime = wNow;
        // A second press on a widget that carries text edits that text in place.
        if (wDouble && HasTextProperty(wHit)) {
            Select(wHit);
            OpenTextEdit(wHit);
            return true;
        }
        // A press on the selected widget keeps it, so the drag can move it.
        // A press on a child selects that child. The parent is chosen in the tree.
        if ((m_Selected != nullptr) && (wHit == m_Selected)) {
            return true;
        }
        Select(wHit);
        return true;
    }

    tBool tDesignPick::onMouseUp(SkScalar, SkScalar, skui::ModifierKey) {
        return true;
    }

    void tDesignPick::onPaint(SkCanvas* sCanvas) {
        // Children are clipped to Inner. This layer does not paint like a normal
        // widget, so Inner stayed empty and hid the in-place editor and its caret.
        // .pick has no background, so the page underneath stays visible.
        if ((sCanvas != nullptr) && (Width() > 0) && (Height() > 0)) {
            SetMarginBorderAndPadding();
            m_DelegateCss.DrawBorder(sCanvas);
        }
        if ((m_Selected == nullptr) || (sCanvas == nullptr)) {
            return;
        }
        // The layer covers the whole surface, so a widget taller than the page would draw
        // its frame over the style panel. The frame stays inside Design, like the widget.
        tWidget* wSurface = Parent();
        tWidget* wDesign = (wSurface == nullptr) ? nullptr : wSurface->Find("Design");
        if (wDesign == nullptr) {
            return;
        }
        SkRect wPage = SkRect::MakeXYWH(wDesign->X() - X(), wDesign->Y() - Y(), wDesign->Width(), wDesign->Height());
        SkRect wAbs = m_Selected->AbsoluteRect();
        SkPoint wOrigin;
        PointChildToGlobal(0, 0, wOrigin);
        SkRect wRect = SkRect::MakeXYWH(wAbs.fLeft - wOrigin.fX, wAbs.fTop - wOrigin.fY, wAbs.width(), wAbs.height());
        if (!SkRect::Intersects(wPage, wRect)) {
            return;
        }
        tWindow* wWindow = Window();
        if ((wWindow == nullptr) || (wWindow->FormatRoot() == nullptr)) {
            return;
        }
        if (m_Selection.Format() == nullptr) {
            m_Selection.InitFormat(wWindow->FormatRoot(), "selection", "");
        }
        if (m_Selection.Format() == nullptr) {
            return;
        }
        SkAutoCanvasRestore wRestore(sCanvas, true);
        sCanvas->clipRect(wPage);
        m_Selection.SetMarginBorderAndPadding(wRect, Zoom());
        m_Selection.DrawBorder(sCanvas);
    }

    void DesignSelect(tWindow* sWindow, tWidget* sWidget) {
        if (sWindow == nullptr) {
            return;
        }
        tDesignPick* wPick = sWindow->FindWidget<tDesignPick>("DesignPick");
        if (wPick != nullptr) {
            wPick->Select(sWidget);
        }
        SyncDesignTree(sWindow, sWidget);
    }

}
