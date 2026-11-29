//=============================================================================
// SKWidget Switch
/**
 * @page SkSwitch
 * @par
 * @par SkSwitch for modify Text
 */
 //! Class ancestor of all classes
//=============================================================================
#include "../include/SkSwitch.hpp"

#include "include/core/SkData.h"
#include "include/core/SkRRect.h"

#include <cstring>

namespace SkUI {

namespace {

    // Fallback glyphs. A file already stored under one of these keys is left in place.
    void EnsureSwitchSvg(tResourceRoot* sRoot) {
        static tBool sLoaded = false;
        if (sLoaded || (sRoot == nullptr)) {
            return;
        }
        sLoaded = true;
        const tChar* wOn =
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"48\" height=\"24\" viewBox=\"0 0 48 24\">"
            "<rect x=\"1\" y=\"1\" width=\"46\" height=\"22\" rx=\"11\" fill=\"#1A73E8\"/>"
            "<circle cx=\"36\" cy=\"12\" r=\"8\" fill=\"#FFFFFF\"/>"
            "</svg>";
        const tChar* wOff =
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"48\" height=\"24\" viewBox=\"0 0 48 24\">"
            "<rect x=\"1\" y=\"1\" width=\"46\" height=\"22\" rx=\"11\" fill=\"#D5DDE6\"/>"
            "<circle cx=\"12\" cy=\"12\" r=\"8\" fill=\"#FFFFFF\"/>"
            "</svg>";
        sRoot->LoadSvgFromData("toggle_on", SkData::MakeWithCopy(wOn, std::strlen(wOn)));
        sRoot->LoadSvgFromData("toggle_off", SkData::MakeWithCopy(wOff, std::strlen(wOff)));
    }

}

    tSwitch::tSwitch() : tLabel(),
        m_SvgKeyOn("toggle_on"),
        m_SvgKeyOff("toggle_off"),
        m_Check(false) {}


    tSwitch::tSwitch(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) : tLabel(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable),
        m_SvgKeyOn("toggle_on"),
        m_SvgKeyOff("toggle_off"),
        m_Check(false) {}

    tSwitch::~tSwitch() {}

    void tSwitch::Toggle() {
        Check(!m_Check);
    }

    tString tSwitch::InternalClass() { return("switch"); }

    void tSwitch::ReadSvg(tXmlNode* sNode) {
        tString wOn = sNode->AttributeString("svg-on");
        if (wOn != "") {
            SvgKeyOn(wOn);
        }
        tString wOff = sNode->AttributeString("svg-off");
        if (wOff != "") {
            SvgKeyOff(wOff);
        }
    }

    void tSwitch::SvgKeyOn(tString sSvgKey) { m_SvgKeyOn = sSvgKey; }
    tString tSwitch::SvgKeyOn() { return(m_SvgKeyOn); }

    void tSwitch::SvgKeyOff(tString sSvgKey) { m_SvgKeyOff = sSvgKey; }
    tString tSwitch::SvgKeyOff() { return(m_SvgKeyOff); }

    tBool tSwitch::Check() { return(m_Check); }

    void tSwitch::ReadXML(tXmlNode* sNode) {
        tLabel::ReadXML(sNode);
        Check(sNode->AttributeBool("checked", false));
    }

    void tSwitch::Properties(vector<tPropertyDesc>& sList) {
        tLabel::Properties(sList);
        AddProperty(sList, "checked", "Content", tPropertyKind::Bool, "true|false");
        AddProperty(sList, "svg-on", "Content", tPropertyKind::Text);
        AddProperty(sList, "svg-off", "Content", tPropertyKind::Text);
    }

    tBool tSwitch::PropertyText(const tChar* sName, tString& sValue) {
        if (tLabel::PropertyText(sName, sValue)) {
            return true;
        }
        tString wName = (sName != nullptr) ? tString(sName) : tString();
        if (wName == "checked") { sValue = Check() ? "true" : "false"; return true; }
        if (wName == "svg-on") { sValue = SvgKeyOn(); return true; }
        if (wName == "svg-off") { sValue = SvgKeyOff(); return true; }
        return false;
    }

    tBool tSwitch::SetPropertyText(const tChar* sName, const tString& sValue) {
        tString wName = (sName != nullptr) ? tString(sName) : tString();
        if (wName == "checked") { Check((sValue == "true") || (sValue == "1")); return true; }
        if (wName == "svg-on") { SvgKeyOn(sValue); Invalidate(); return true; }
        if (wName == "svg-off") { SvgKeyOff(sValue); Invalidate(); return true; }
        return tLabel::SetPropertyText(sName, sValue);
    }

    void tSwitch::Check(tBool sCheck) {
        if (m_Check == sCheck) {
            return;
        }
        m_Check = sCheck;
        InvalidateSelf();
        Changed.Emit(this, m_Check);
    }

    // Pill inside the padding box so the left cap is not clipped.
    SkRect SwitchIconRect(const SkRect& sContent, SkSize sSize) {
        SkRect wContent = sContent;
        wContent.inset(1, 1);
        SkScalar wAspect = 2;
        if (sSize.fWidth > 0 && sSize.fHeight > 0) {
            wAspect = sSize.fWidth / sSize.fHeight;
        }
        SkScalar wHeight = wContent.height();
        if (wHeight < 1) {
            wHeight = 1;
        }
        SkScalar wWidth = wHeight * wAspect;
        SkScalar wTop = wContent.centerY() - wHeight * 0.5f;
        return SkRect::MakeXYWH(wContent.fLeft, wTop, wWidth, wHeight);
    }

    // Pill and knob. accent-color is the on track, accent-off is the off track.
    void DrawSwitchIcon(SkCanvas* sCanvas, const SkRect& sIcon, SkColor sTrack, tBool sOn) {
        SkPaint wPaint;
        wPaint.setAntiAlias(true);
        wPaint.setColor(sTrack);
        SkScalar wRadius = sIcon.height() * 0.5f;
        sCanvas->drawRRect(SkRRect::MakeRectXY(sIcon, wRadius, wRadius), wPaint);

        SkScalar wKnob = sIcon.height() * (8.f / 24.f);
        SkScalar wCenterX = sOn ? (sIcon.fRight - sIcon.height() * 0.5f) : (sIcon.fLeft + sIcon.height() * 0.5f);
        wPaint.setColor(SK_ColorWHITE);
        sCanvas->drawCircle(wCenterX, sIcon.centerY(), wKnob, wPaint);
    }

    SkRect tSwitch::TextRect() {
        SkRect wContent = PaddingRect();
        SkRect wRect = wContent;
        tResourceRoot* wResourceRoot = Window()->ResourceRoot();
        EnsureSwitchSvg(wResourceRoot);
        tString wKey = m_Check ? m_SvgKeyOn : m_SvgKeyOff;
        SkSize wSize = (wKey != "" && wResourceRoot != nullptr) ? wResourceRoot->ContainerSvgSize(wKey) : SkSize{ 0, 0 };
        wRect.fLeft = SwitchIconRect(wContent, wSize).fRight + 12;
        return(wRect);
    }

    void tSwitch::onPaint(SkCanvas* sCanvas) {
        tLabel::onPaint(sCanvas);
        tResourceRoot* wResourceRoot = Window()->ResourceRoot();
        EnsureSwitchSvg(wResourceRoot);
        tString wKey = m_Check ? m_SvgKeyOn : m_SvgKeyOff;
        SkSize wSize = (wKey != "" && wResourceRoot != nullptr) ? wResourceRoot->ContainerSvgSize(wKey) : SkSize{ 48, 24 };
        SkRect wIcon = SwitchIconRect(PaddingRect(), wSize);

        const tFormatCss* wFormat = Format();
        tBool wHasAccent = wFormat != nullptr && (!wFormat->AccentColor().NotUse() || !wFormat->AccentOff().NotUse());
        if (wHasAccent) {
            const SkColor wOn = SkColorSetARGB(0xFF, 0x1A, 0x73, 0xE8);
            const SkColor wOff = SkColorSetARGB(0xFF, 0xD5, 0xDD, 0xE6);
            SkColor wTrack = m_Check ? wOn : wOff;
            if (m_Check && !wFormat->AccentColor().NotUse()) {
                wTrack = wFormat->AccentColor().Color();
            } else if (!m_Check && !wFormat->AccentOff().NotUse()) {
                wTrack = wFormat->AccentOff().Color();
            }
            DrawSwitchIcon(sCanvas, wIcon, wTrack, m_Check);
            return;
        }
        if (wKey == "") {
            return;
        }
        wResourceRoot->PaintSvg(wKey, sCanvas, wIcon);
    }

    tBool tSwitch::onChar(SkUnichar  sChar, skui::ModifierKey sModifierKey) {
        // Like a browser: only the space bar toggles. Tab, Enter and other
        // control characters reach the newly focused widget and must be ignored.
        if (sChar != ' ') {
            return(false);
        }
        Toggle();
        return(true);
    }

    tBool tSwitch::onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        tWidget::onMouseDown(sX, sY, sModifierKey);
        Toggle();
        return(true);
    }

    tBool tSwitch::onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        tWidget::onMouseUp(sX, sY, sModifierKey);
        return(true);
    }


}; // end of namsspace SkUI
