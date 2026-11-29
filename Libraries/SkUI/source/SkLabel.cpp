
//=============================================================================
// SKWidget Label
/**
 * @page SkLabel
 * @par
 * @par SkLabel for modify Text
 */
 //! Class ancestor of all classes
//=============================================================================

#include "../include/SkLabel.hpp"
#include <SkApplication.hpp>


namespace SkUI {

    tLabel::tLabel() : tWidget() {}

    tLabel::tLabel(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) : 
        SkUI::tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable) {}

    tLabel::~tLabel() {}


    tString tLabel::InternalClass() { return("label"); }

    void tLabel::Text(tString sText) { m_Text = sText; }
    tString tLabel::Text() { return(m_Text); }

    void tLabel::ReadXML(tXmlNode* sNode) {
        tWidget::ReadXML(sNode);
        Text(sNode->AttributeString("text"));
    }

    void tLabel::Properties(vector<tPropertyDesc>& sList) {
        tWidget::Properties(sList);
        AddProperty(sList, "text", "Content", tPropertyKind::Text);
    }

    tBool tLabel::PropertyText(const tChar* sName, tString& sValue) {
        if (tWidget::PropertyText(sName, sValue)) {
            return true;
        }
        if (tString(sName != nullptr ? sName : "") == "text") {
            sValue = Text();
            return true;
        }
        return false;
    }

    tBool tLabel::SetPropertyText(const tChar* sName, const tString& sValue) {
        if (tString(sName != nullptr ? sName : "") == "text") {
            Text(sValue);
            Invalidate();
            return true;
        }
        return tWidget::SetPropertyText(sName, sValue);
    }

    void tLabel::IntrinsicText(SkScalar& sWidth, SkScalar& sHeight) {
        tFormatCss* wFormat = m_DelegateCss.Format();
        if (wFormat != nullptr) {
            m_DelegateText.SetFormat(wFormat, Zoom());
        }
        sWidth = 0;
        sHeight = m_DelegateText.FontSize();
        if (m_Text.empty()) {
            return;
        }
        SkScalar wSize = 0;
        m_DelegateText.GetTextRunAdvances(m_Text, nullptr, wSize);
        sWidth = wSize;
        sHeight = m_DelegateText.TextHeight();
    }

    SkRect tLabel::TextRect() {
        return(PaddingRect());
    }

    void tLabel::ApplyFormat() {
        tWidget::ApplyFormat();
        tFormatCss* wFormat = m_DelegateCss.Format();
        m_DelegateText.SetFormat(wFormat, Zoom());
    }

    void tLabel::ApplyFormat(tString sKey, tBool sInvalidate) {
        tWidget::ApplyFormat(sKey, sInvalidate);
        tFormatCss* wFormat = m_DelegateCss.Format();
        m_DelegateText.SetFormat(wFormat, Zoom());
    }

    void tLabel::onPaint(SkCanvas* sCanvas) {
        tWidget::onPaint(sCanvas);
        m_DelegateText.Rect(TextRect());
        SkScalar* wCharSize = (SkScalar*)tApplication::Instance()->AllocTemporary(sizeof(SkScalar) * m_Text.length());
        SkScalar wTotalSize;
        m_DelegateText.GetTextRunAdvances(m_Text, wCharSize, wTotalSize);
        m_DelegateText.DrawText(sCanvas, m_Text);
    }

}; // end of namsspace SkUI