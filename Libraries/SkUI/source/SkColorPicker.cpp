//=============================================================================
// SKWidget ColorPicker
/**
 * @page SkColorPicker
 * @par
 * @par Hue ring around a saturation/value square. The ring is an opaque
 * sweep gradient. The square is an HSV bitmap: a linear gradient that
 * fades through alpha paints black on the WebGL backend. Picking is
 * geometric: no pixel is read back.
 */
//=============================================================================

#include "../include/SkColorPicker.hpp"
#include "../include/SkWindow.hpp"

#include "include/core/SkBitmap.h"
#include "include/core/SkImage.h"
#include "include/effects/SkGradient.h"

#include <cmath>
#include <cstdlib>

namespace SkUI {

    const SkScalar Constante_Pi = SkScalar(3.14159265358979);
    // Share of the radius taken by the ring.
    const SkScalar kRingShare = SkScalar(0.22);
    // Gap between the hole of the ring and the square, as a share of the radius.
    const SkScalar kGapShare = SkScalar(0.06);
    // Pointer tolerance around the ring and the square, in device pixels.
    const SkScalar kHitSlop = SkScalar(4);

    static SkScalar Clamp01(SkScalar sValue) {
        if (sValue < 0) return(0);
        if (sValue > 1) return(1);
        return(sValue);
    }

    // Visitor ColorPicker =======================================================
    tVisitorColorPicker::tVisitorColorPicker() : tVisitor() {};

    void tVisitorColorPicker::onClick(tColorPicker* sSender, SkColor sColor) {}


    // ColorPicker Widget =========================================================
    tColorPicker::tColorPicker() : tWidget(),
        m_Hue(0), m_Saturation(1), m_Value(1), m_Drag(tDrag::None),
        m_Center{ 0, 0 }, m_RadiusMin(0), m_RadiusMax(0), m_Square(SkRect::MakeEmpty()) {}

    tColorPicker::tColorPicker(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) :
        SkUI::tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable),
        m_Hue(0), m_Saturation(1), m_Value(1), m_Drag(tDrag::None),
        m_Center{ 0, 0 }, m_RadiusMin(0), m_RadiusMax(0), m_Square(SkRect::MakeEmpty()) {}

    tColorPicker::~tColorPicker() {}

    tString tColorPicker::InternalClass() { return("color_picker"); }

    void tColorPicker::IntrinsicText(SkScalar& sWidth, SkScalar& sHeight) {
        SkRect wChrome = m_DelegateCss.MarginBorderPaddingRect();
        SkScalar wInner = m_Size.fX - wChrome.fLeft - wChrome.fRight;
        if (wInner < 1) {
            wInner = 1;
        }
        sWidth = wInner;
        sHeight = wInner;
    }

    void tColorPicker::Visitor(tVisitorColorPicker* sVisitor) { tWidget::Visitor(sVisitor); }
    tVisitorColorPicker* tColorPicker::Visitor() { return(dynamic_cast<tVisitorColorPicker*>(m_Visitor)); }

    tVisitorColorPicker* tColorPicker::GetVisitor() {
        tVisitorColorPicker* wVisitor = dynamic_cast<tVisitorColorPicker*>(m_Visitor);
        if (wVisitor == nullptr) {
            return(&m_VisitorDefault);
        }
        return(wVisitor);
    }

    // Color ====================================================================
    SkColor tColorPicker::Color() {
        SkScalar wHSV[3] = { m_Hue, m_Saturation, m_Value };
        return(SkHSVToColor(255, wHSV));
    }

    void tColorPicker::Color(SkColor sColor) {
        SkScalar wHSV[3];
        SkColorToHSV(sColor | 0xFF000000, wHSV);
        // A gray has no hue: keep the current one so the ring marker does not jump.
        if (wHSV[1] <= 0) {
            wHSV[0] = m_Hue;
        }
        SetHSV(wHSV[0], wHSV[1], wHSV[2]);
    }

    void tColorPicker::SetHSV(SkScalar sHue, SkScalar sSaturation, SkScalar sValue) {
        SkColor wBefore = Color();
        m_Hue = sHue;
        m_Saturation = Clamp01(sSaturation);
        m_Value = Clamp01(sValue);
        // Wrap the hue into 0..360.
        while (m_Hue < 0) m_Hue += 360;
        while (m_Hue >= 360) m_Hue -= 360;
        InvalidateSelf();
        SkColor wAfter = Color();
        if (wAfter == wBefore) {
            return;
        }
        GetVisitor()->onClick(this, wAfter);
        Changed.Emit(this, wAfter);
    }

    void tColorPicker::ReadXML(tXmlNode* sNode) {
        tWidget::ReadXML(sNode);
        const tChar* wText = sNode->Attribute("color");
        if ((wText == nullptr) || (wText[0] == 0)) {
            return;
        }
        if (wText[0] == '#') {
            wText++;
        }
        tChar* wEnd = nullptr;
        unsigned long wRgb = std::strtoul(wText, &wEnd, 16);
        if ((wEnd == nullptr) || (*wEnd != 0)) {
            return;
        }
        Color(SkColor(wRgb) | 0xFF000000);
    }

    // Geometry =================================================================
    void tColorPicker::ComputeGeometry() {
        SkRect wRect = m_DelegateCss.PaddingRect();
        m_Center.fX = wRect.centerX();
        m_Center.fY = wRect.centerY();
        SkScalar wSide = wRect.width() < wRect.height() ? wRect.width() : wRect.height();
        m_RadiusMax = wSide * 0.5f;
        SkScalar wThickness = m_RadiusMax * kRingShare;
        if (wThickness < 2) {
            wThickness = 2;
        }
        m_RadiusMin = m_RadiusMax - wThickness;
        if (m_RadiusMin < 0) {
            m_RadiusMin = 0;
        }
        // The square is inscribed in the hole, a small gap away from the ring.
        SkScalar wHole = m_RadiusMin - m_RadiusMax * kGapShare;
        SkScalar wHalf = wHole / std::sqrt(SkScalar(2));
        if (wHalf < 1) {
            wHalf = 1;
        }
        m_Square = SkRect::MakeLTRB(m_Center.fX - wHalf, m_Center.fY - wHalf, m_Center.fX + wHalf, m_Center.fY + wHalf);
    }

    SkScalar tColorPicker::HueByPoint(SkScalar sX, SkScalar sY) {
        // Same origin and direction as the sweep gradient: 0 at 3 o'clock, clockwise on screen.
        SkScalar wDegrees = std::atan2(sY - m_Center.fY, sX - m_Center.fX) * SkScalar(180) / Constante_Pi;
        if (wDegrees < 0) {
            wDegrees += 360;
        }
        return(wDegrees);
    }

    void tColorPicker::ApplyFormat() {
        tWidget::ApplyFormat();
        ComputeGeometry();
    };

    tBool tColorPicker::onResize(SkScalar sWidth, SkScalar sHeight) {
        if ((m_Size.fX == sWidth) && (m_Size.fY == sHeight)) {
            return(false);
        }
        tWidget::onResize(sWidth, sHeight);
        ComputeGeometry();
        return(true);
    }

    // Mouse ====================================================================
    void tColorPicker::Drag(SkScalar sX, SkScalar sY) {
        switch (m_Drag) {
        case tDrag::Hue: {
            SetHSV(HueByPoint(sX, sY), m_Saturation, m_Value);
            break;
        }
        case tDrag::SaturationValue: {
            SkScalar wSaturation = (sX - m_Square.fLeft) / m_Square.width();
            SkScalar wValue = 1 - (sY - m_Square.fTop) / m_Square.height();
            SetHSV(m_Hue, wSaturation, wValue);
            break;
        }
        default: break;
        }
    }

    tBool tColorPicker::onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        tWidget::onMouseDown(sX, sY, sModifierKey);
        ComputeGeometry();
        m_Drag = tDrag::None;
        SkRect wSquare = m_Square.makeOutset(kHitSlop, kHitSlop);
        if (wSquare.contains(sX, sY)) {
            m_Drag = tDrag::SaturationValue;
        } else {
            SkScalar wDx = sX - m_Center.fX;
            SkScalar wDy = sY - m_Center.fY;
            SkScalar wDist = std::sqrt(wDx * wDx + wDy * wDy);
            if ((wDist >= m_RadiusMin - kHitSlop) && (wDist <= m_RadiusMax + kHitSlop)) {
                m_Drag = tDrag::Hue;
            }
        }
        if (m_Drag != tDrag::None) {
            Window()->Capture(this);
            Drag(sX, sY);
        }
        return(true);
    }

    tBool tColorPicker::onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        tWidget::onMouseMove(sX, sY, sModifierKey);
        if ((Window()->Capture() == this) && (m_Drag != tDrag::None)) {
            Drag(sX, sY);
        }
        return(true);
    };

    tBool tColorPicker::onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        tWidget::onMouseUp(sX, sY, sModifierKey);
        m_Drag = tDrag::None;
        Window()->Capture(nullptr);
        return(true);
    }

    // Paint ====================================================================
    void tColorPicker::PaintRing(SkCanvas* sCanvas) {
        SkScalar wThickness = m_RadiusMax - m_RadiusMin;
        if (wThickness <= 0) {
            return;
        }
        // Full hue circle: red, yellow, green, cyan, blue, magenta, red.
        const SkColor4f wColors[] = {
            SkColor4f{ 1, 0, 0, 1 }, SkColor4f{ 1, 1, 0, 1 }, SkColor4f{ 0, 1, 0, 1 },
            SkColor4f{ 0, 1, 1, 1 }, SkColor4f{ 0, 0, 1, 1 }, SkColor4f{ 1, 0, 1, 1 },
            SkColor4f{ 1, 0, 0, 1 }
        };
        SkGradient wGradient(SkGradient::Colors(SkSpan<const SkColor4f>(wColors, 7), SkTileMode::kClamp), SkGradient::Interpolation());
        SkPaint wPaint;
        wPaint.setAntiAlias(true);
        wPaint.setDither(true);
        wPaint.setStyle(SkPaint::kStroke_Style);
        wPaint.setStrokeWidth(wThickness);
        wPaint.setShader(SkShaders::SweepGradient(m_Center, wGradient));
        sCanvas->drawCircle(m_Center, (m_RadiusMin + m_RadiusMax) * 0.5f, wPaint);
    }

    void tColorPicker::PaintSquare(SkCanvas* sCanvas) {
        if ((m_Square.width() < 1) || (m_Square.height() < 1)) {
            return;
        }
        // One sample per destination pixel. A linear gradient that fades through
        // alpha paints as black on the WebGL backend; the hue ring, which is an
        // opaque sweep, does not. Writing the HSV square here matches the desktop.
        tInt wColumns = SkScalarRoundToInt(m_Square.width());
        tInt wRows = SkScalarRoundToInt(m_Square.height());
        if (wColumns < 2) {
            wColumns = 2;
        }
        if (wRows < 2) {
            wRows = 2;
        }
        if (wColumns > 256) {
            wColumns = 256;
        }
        if (wRows > 256) {
            wRows = 256;
        }
        SkBitmap wBitmap;
        if (!wBitmap.tryAllocPixels(SkImageInfo::MakeN32Premul(wColumns, wRows))) {
            return;
        }
        for (tInt wY = 0; wY < wRows; wY++) {
            SkScalar wValue = 1 - (SkScalar(wY) + 0.5f) / SkScalar(wRows);
            uint32_t* wRow = wBitmap.getAddr32(0, wY);
            for (tInt wX = 0; wX < wColumns; wX++) {
                SkScalar wHSV[3] = { m_Hue, (SkScalar(wX) + 0.5f) / SkScalar(wColumns), wValue };
                wRow[wX] = SkPreMultiplyColor(SkHSVToColor(255, wHSV));
            }
        }
        wBitmap.setImmutable();
        sk_sp<SkImage> wImage = wBitmap.asImage();
        if (wImage == nullptr) {
            return;
        }
        SkPaint wPaint;
        wPaint.setAntiAlias(true);
        sCanvas->drawImageRect(wImage, m_Square, SkSamplingOptions(SkFilterMode::kLinear), &wPaint);
    }

    void tColorPicker::PaintMarker(SkCanvas* sCanvas, SkPoint sPoint) {
        SkScalar wRadius = m_RadiusMax * 0.06f;
        if (wRadius < 3) {
            wRadius = 3;
        }
        // A white ring with a dark outline reads on any color.
        SkPaint wPaint;
        wPaint.setAntiAlias(true);
        wPaint.setStyle(SkPaint::kStroke_Style);
        wPaint.setStrokeWidth(3);
        wPaint.setColor(SkColorSetARGB(160, 0, 0, 0));
        sCanvas->drawCircle(sPoint, wRadius, wPaint);
        wPaint.setStrokeWidth(1.5f);
        wPaint.setColor(SK_ColorWHITE);
        sCanvas->drawCircle(sPoint, wRadius, wPaint);
    }

    void tColorPicker::onPaint(SkCanvas* sCanvas) {
        tWidget::onPaint(sCanvas);
        ComputeGeometry();
        if (m_RadiusMax < 1) {
            return;
        }
        PaintRing(sCanvas);
        PaintSquare(sCanvas);
        // Hue marker on the ring.
        SkScalar wRadian = m_Hue * Constante_Pi / SkScalar(180);
        SkScalar wRadius = (m_RadiusMin + m_RadiusMax) * 0.5f;
        PaintMarker(sCanvas, SkPoint{ m_Center.fX + std::cos(wRadian) * wRadius, m_Center.fY + std::sin(wRadian) * wRadius });
        // Saturation/value marker in the square.
        PaintMarker(sCanvas, SkPoint{ m_Square.fLeft + m_Saturation * m_Square.width(), m_Square.fTop + (1 - m_Value) * m_Square.height() });
    }

}; // end of namsspace SkUI
