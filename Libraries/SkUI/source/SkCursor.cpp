
//=============================================================================
// SKWidget Cursor
/**
 * @page SkCursor
 * @par
 * @par SkCursor for modify Text
 */
 //! Class ancestor of all classes
//=============================================================================

#include "../include/SkCursor.hpp"
#include "../include/SkWindow.hpp"

#include <SkApplication.hpp>

namespace SkUI {

    tCursor::tCursor() : tWidget(), m_FlipFlap(0),m_Color(t_Color::Transparent)  {
        m_DelegatePos.Display(tDisplay::Absolute);
        m_Visible = false;
        m_Focusable = false;
        m_Id="Cursor";
    }

    
    tCursor::~tCursor() {}

    void tCursor::Black() {
        // Show immediately and restart the on-phase after a move.
        m_FlipFlap = 1;
        m_Color = t_Color::Black;
        if (Parent() != nullptr) {
            Parent()->InvalidateSelf();
        } else {
            InvalidateSelf();
        }
    }

    void tCursor::FlipFlap() {
        if (m_Visible) {
            m_FlipFlap = (m_FlipFlap == 0) ? 1 : 0;
            m_Color = (m_FlipFlap == 0) ? t_Color::Transparent : t_Color::Black;
        }
    }

    void tCursor::onPaint(SkCanvas* sCanvas) {
        // A transparent clear fills black on an opaque surface, so the off phase
        // must draw nothing and let the editor repaint the text underneath.
        if ((m_Color == t_Color::Transparent) || (Width() <= 0) || (Height() <= 0)) {
            return;
        }
        SkPaint wPaint;
        wPaint.setStyle(SkPaint::kFill_Style);
        wPaint.setColor(m_Color);
        sCanvas->drawRect(SkRect::MakeWH(Width(), Height()), wPaint);
    }


    void tCursor::onTimer() {
        if (Visible()) {
            FlipFlap();
            if (Parent() != nullptr) {
                Parent()->InvalidateSelf();
            } else {
                InvalidateSelf();
            }
        }
    }

    // The caret is drawn on top of the editor. Mouse events belong to the editor.
    tBool tCursor::onMouseDown(SkScalar, SkScalar, skui::ModifierKey) { return(false); }
    tBool tCursor::onMouseMove(SkScalar, SkScalar, skui::ModifierKey) { return(false); }
    tBool tCursor::onMouseUp(SkScalar, SkScalar, skui::ModifierKey) { return(false); }


}; // end of namsspace SkUI
