
//=============================================================================
// SKWidget Root
/**
 * @page SkRoot
 * @par
 * @par SkRoot for modify Text
 */
 //! Class ancestor of all classes
//=============================================================================

#include "../include/SkRoot.hpp"
#include "../include/SkApplication.hpp"

namespace SkUI {

    tRoot::tRoot() : tWidget() {}

    tRoot::tRoot(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) : SkUI::tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable) {
        m_SwapColor = false;
    }

    tRoot::~tRoot() {}

    tString tRoot::InternalClass() { return("root"); }

    void tRoot::Text(tString sText) { m_Text = sText; }
    tString tRoot::Text() { return(m_Text); }

    void tRoot::ApplyFormat() {
        tWidget::ApplyFormat();
        tFormatCss* wFormat = m_DelegateCss.Format();
        m_DelegateText.SetFormat(wFormat, Zoom());
    };

    void tRoot::onPaint(SkCanvas* sCanvas) {
        tWidget::onPaint(sCanvas);
        
        /*
#ifdef _DEBUG
        m_SwapColor = !m_SwapColor;
        SkColor wColor;
        if (m_SwapColor) {
            wColor=t_Color::Red;
        }  else {
            wColor=t_Color::Yellow;
        }
              
        SkPaint wPaint;
        wPaint.setColor(wColor);
        SkRect wRect = SkRect{ 2,12,100,50 };
        m_DelegateText.Rect(wRect);// LocalBounds());
        sCanvas->drawRect(wRect, wPaint);
        SkScalar* wCharSize = (SkScalar*)tApplication::Instance()->AllocTemporary(sizeof(SkScalar) * m_Text.length());
        SkScalar wTotalSize;
        m_DelegateText.GetTextRunAdvances(m_Text, wCharSize, wTotalSize);
        
        m_DelegateText.DrawText(sCanvas, m_Text);
#endif
    */
    }

}; // end of namsspace SkUI
