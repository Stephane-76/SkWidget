//=============================================================================
// SKWidget Check
/**
 * @page SkCheck
 * @par
 * @par SkCheck for modify Text
 */
 //! Class ancestor of all classes
//=============================================================================
#include "../include/SkCheck.hpp"
#include "../include/SkWindow.hpp"

#include "include/core/SkData.h"
#include "include/core/SkPathBuilder.h"

#include <cstring>

namespace SkUI {

namespace {

    // Fallback glyph. A file already stored under this key is left in place.
    void EnsureCheckSvg(tResourceRoot* sRoot) {
        static tBool sLoaded = false;
        if (sLoaded || (sRoot == nullptr)) {
            return;
        }
        sLoaded = true;
        const tChar* wSvg =
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"24\" height=\"24\" viewBox=\"0 0 24 24\">"
            "<rect x=\"1\" y=\"1\" width=\"22\" height=\"22\" rx=\"4\" fill=\"#1A73E8\"/>"
            "<path d=\"M6.2 12.2 L10.2 16.2 L17.8 8.2\" fill=\"none\" stroke=\"#FFFFFF\" stroke-width=\"2.4\" stroke-linecap=\"round\" stroke-linejoin=\"round\"/>"
            "</svg>";
        sk_sp<SkData> wData = SkData::MakeWithCopy(wSvg, std::strlen(wSvg));
        sRoot->LoadSvgFromData("check", wData);
    }

}

    tCheck::tCheck() : tLabel(), 
        m_SvgKey("check"),
        m_Check(true) {}

    tCheck::tCheck(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) : tLabel(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable),
        m_SvgKey("check"),
        m_Check(true) {}

    tCheck::~tCheck() {}

    tString tCheck::InternalClass() { return("check"); }

    void tCheck::ReadSvg(tXmlNode* sNode) {
        tString wKey = sNode->AttributeString("svg-icon");
        if (wKey != "") {
            SvgKey(wKey);
        }
    }

    void tCheck::Toggle() {
        Check(!m_Check);
    }

    void tCheck::SvgKey(tString sSvgKey) { m_SvgKey = sSvgKey; }
    tString tCheck::SvgKey() { return(m_SvgKey); }

    tBool tCheck::Check() { return(m_Check); }

    void tCheck::ReadXML(tXmlNode* sNode) {
        tLabel::ReadXML(sNode);
        Check(sNode->AttributeBool("checked", true));
    }

    void tCheck::Properties(vector<tPropertyDesc>& sList) {
        tLabel::Properties(sList);
        AddProperty(sList, "checked", "Content", tPropertyKind::Bool, "true|false");
        AddProperty(sList, "svg-icon", "Content", tPropertyKind::Text);
    }

    tBool tCheck::PropertyText(const tChar* sName, tString& sValue) {
        if (tLabel::PropertyText(sName, sValue)) {
            return true;
        }
        tString wName = (sName != nullptr) ? tString(sName) : tString();
        if (wName == "checked") { sValue = m_Check ? "true" : "false"; return true; }
        if (wName == "svg-icon") { sValue = m_SvgKey; return true; }
        return false;
    }

    tBool tCheck::SetPropertyText(const tChar* sName, const tString& sValue) {
        tString wName = (sName != nullptr) ? tString(sName) : tString();
        if (wName == "checked") { Check((sValue == "true") || (sValue == "1")); return true; }
        if (wName == "svg-icon") { SvgKey(sValue); Invalidate(); return true; }
        return tLabel::SetPropertyText(sName, sValue);
    }

    void tCheck::Check(tBool sCheck) {
        if (m_Check == sCheck) {
            return;
        }
        m_Check = sCheck;
        InvalidateSelf();
        Changed.Emit(this, m_Check);
    }

    // Square icon inside the padding box. Drawing from the widget edge is clipped
    // by the padding clip, which cuts the left rounded corners.
    SkRect CheckIconRect(const SkRect& sContent, SkScalar sMaxSide) {
        SkRect wContent = sContent;
        wContent.inset(1, 1);
        SkScalar wSide = wContent.height();
        if (wSide < 1) {
            wSide = 1;
        }
        // A check mark stays 24px. A taller row does not grow the icon.
        if ((sMaxSide > 0) && (wSide > sMaxSide)) {
            wSide = sMaxSide;
        }
        SkScalar wTop = wContent.centerY() - wSide * 0.5f;
        return SkRect::MakeXYWH(wContent.fLeft, wTop, wSide, wSide);
    }

    // Checked fill is accent-color. Unchecked fill is accent-off, without the mark.
    void DrawCheckIcon(SkCanvas* sCanvas, const SkRect& sIcon, SkColor sFill, tBool sChecked) {
        SkPaint wPaint;
        wPaint.setAntiAlias(true);
        wPaint.setColor(sFill);
        SkScalar wRadius = sIcon.width() * 0.16f;
        sCanvas->drawRRect(SkRRect::MakeRectXY(sIcon, wRadius, wRadius), wPaint);
        if (!sChecked) {
            return;
        }

        SkPathBuilder wMark;
        wMark.moveTo(sIcon.fLeft + sIcon.width() * 0.26f, sIcon.centerY());
        wMark.lineTo(sIcon.fLeft + sIcon.width() * 0.42f, sIcon.fTop + sIcon.height() * 0.67f);
        wMark.lineTo(sIcon.fLeft + sIcon.width() * 0.74f, sIcon.fTop + sIcon.height() * 0.34f);
        wPaint.setColor(SK_ColorWHITE);
        wPaint.setStyle(SkPaint::kStroke_Style);
        wPaint.setStrokeWidth(sIcon.width() * 0.1f);
        wPaint.setStrokeCap(SkPaint::kRound_Cap);
        wPaint.setStrokeJoin(SkPaint::kRound_Join);
        sCanvas->drawPath(wMark.detach(), wPaint);
    }

    SkRect tCheck::TextRect() {
        SkRect wRect = PaddingRect();
        SkScalar wMax = 24 * Zoom();
        if (wMax < 1) {
            wMax = 24;
        }
        wRect.fLeft = CheckIconRect(wRect, wMax).fRight + 12;
        return(wRect);
    }

    void tCheck::onPaint(SkCanvas* sCanvas) {
        EnsureCheckSvg(Window()->ResourceRoot());
        tLabel::onPaint(sCanvas);
        SkScalar wMax = 24 * Zoom();
        if (wMax < 1) {
            wMax = 24;
        }
        SkRect wIcon = CheckIconRect(PaddingRect(), wMax);
        const tFormatCss* wFormat = Format();
        tBool wHasAccent = wFormat != nullptr && (!wFormat->AccentColor().NotUse() || !wFormat->AccentOff().NotUse());
        if (wHasAccent) {
            const SkColor wOn = SkColorSetARGB(0xFF, 0x1A, 0x73, 0xE8);
            const SkColor wOff = SkColorSetARGB(0xFF, 0xD5, 0xDD, 0xE6);
            SkColor wFill = m_Check ? wOn : wOff;
            if (m_Check && !wFormat->AccentColor().NotUse()) {
                wFill = wFormat->AccentColor().Color();
            } else if (!m_Check && !wFormat->AccentOff().NotUse()) {
                wFill = wFormat->AccentOff().Color();
            }
            DrawCheckIcon(sCanvas, wIcon, wFill, m_Check);
            return;
        }
        if (!m_Check) {
            return;
        }
        if (m_SvgKey != "") {
            tResourceRoot* wResourceRoot = Window()->ResourceRoot();
            wResourceRoot->PaintSvg(m_SvgKey, sCanvas, wIcon);
        }
    }

    tBool tCheck::onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        tWidget::onMouseDown(sX, sY, sModifierKey);
        Toggle();
        return(true);
    }

    tBool tCheck::onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        tWidget::onMouseUp(sX, sY, sModifierKey);
        return(true);
    }
    tBool tCheck::onChar(SkUnichar sChar, skui::ModifierKey sModifierKey) {
        // Like a browser: only the space bar toggles. Tab, Enter and other
        // control characters reach the newly focused widget and must be ignored.
        if (sChar != ' ') {
            return(false);
        }
        Toggle();
        return(true);
    }


}; // end of namsspace SkUI