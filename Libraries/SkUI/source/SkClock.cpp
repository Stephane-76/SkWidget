#include "../include/SkClock.hpp"
#include "../include/SkWindow.hpp"

#include <cmath>
#include <cstring>
#include <ctime>

namespace SkUI {

    tClock::tClock() : tWidget() {}

    tClock::tClock(tString sId, tDisplay sDisplay,tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) : SkUI::tWidget(sId,sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable) {}

    tClock::~tClock() {}

    tString tClock::InternalClass() { return("clock"); }

    void tClock::ApplyFormat() {
        tWidget::ApplyFormat();
        // The face is redrawn from the wall clock once a second.
        if (Window() != nullptr) {
            Window()->AddTimer(this, tDuration(1));
        }
    }

namespace {

    // Degrees clockwise from 12. Skia rotation is clockwise, and -Y is up.
    void DrawHand(SkCanvas* sCanvas, SkScalar sDegrees, SkScalar sLength, SkScalar sWidth, SkColor sColor) {
        SkPaint wPaint;
        wPaint.setAntiAlias(true);
        wPaint.setStyle(SkPaint::kStroke_Style);
        wPaint.setStrokeCap(SkPaint::kRound_Cap);
        wPaint.setStrokeWidth(sWidth);
        wPaint.setColor(sColor);
        sCanvas->save();
        sCanvas->rotate(sDegrees);
        sCanvas->drawLine(0, sLength * 0.12f, 0, -sLength, wPaint);
        sCanvas->restore();
    }

    void DrawHourNumber(SkCanvas* sCanvas, int sHour, SkScalar sRadius, const SkFont& sFont, const SkPaint& sPaint) {
        char wText[3];
        if (sHour >= 10) {
            wText[0] = '1';
            wText[1] = static_cast<char>('0' + (sHour - 10));
            wText[2] = 0;
        } else {
            wText[0] = static_cast<char>('0' + sHour);
            wText[1] = 0;
        }
        SkRect wBounds;
        sFont.measureText(wText, strlen(wText), SkTextEncoding::kUTF8, &wBounds);
        SkScalar wRadians = sHour * 30.f * SK_ScalarPI / 180.f;
        SkScalar wX = std::sin(wRadians) * sRadius - wBounds.centerX();
        SkScalar wY = -std::cos(wRadians) * sRadius - wBounds.centerY();
        sCanvas->drawSimpleText(wText, strlen(wText), SkTextEncoding::kUTF8, wX, wY, sFont, sPaint);
    }

    // Twelve long marks, and a short mark for every other minute.
    void DrawTicks(SkCanvas* sCanvas, SkScalar sRadius) {
        SkPaint wMinute;
        wMinute.setAntiAlias(true);
        wMinute.setStyle(SkPaint::kStroke_Style);
        wMinute.setStrokeCap(SkPaint::kRound_Cap);
        wMinute.setColor(SK_ColorBLACK);
        SkScalar wMinuteWidth = sRadius * 0.012f;
        if (wMinuteWidth < 1) wMinuteWidth = 1;
        SkPaint wHour = wMinute;
        wHour.setStrokeWidth(wMinuteWidth * 1.8f);
        wMinute.setStrokeWidth(wMinuteWidth);
        for (int wIndex = 0; wIndex < 60; wIndex++) {
            sCanvas->save();
            sCanvas->rotate(wIndex * 6.f);
            if (wIndex % 5 == 0) {
                sCanvas->drawLine(0, -sRadius * 0.82f, 0, -sRadius * 0.96f, wHour);
            } else {
                sCanvas->drawLine(0, -sRadius * 0.90f, 0, -sRadius * 0.96f, wMinute);
            }
            sCanvas->restore();
        }
    }

} // namespace

    void tClock::onPaint(SkCanvas* sCanvas) {
        tWidget::onPaint(sCanvas);

        SkRect wContent = PaddingRect();
        SkScalar wSide = wContent.width();
        if (wContent.height() < wSide) {
            wSide = wContent.height();
        }
        if (wSide < 1) {
            return;
        }
        SkScalar wRadius = wSide * 0.5f;
        const SkColor wOrange = 0xFFE8942A;

        std::time_t wNow = std::time(nullptr);
        std::tm wLocal{};
#if defined(_WIN32)
        localtime_s(&wLocal, &wNow);
#else
        localtime_r(&wNow, &wLocal);
#endif
        int wHour = wLocal.tm_hour % 12;
        int wMinute = wLocal.tm_min;
        int wSecond = wLocal.tm_sec;

        sCanvas->save();
        sCanvas->translate(wContent.centerX(), wContent.centerY());

        SkPaint wFace;
        wFace.setAntiAlias(true);
        wFace.setColor(SK_ColorWHITE);
        sCanvas->drawCircle(0, 0, wRadius, wFace);

        DrawTicks(sCanvas, wRadius);

        // A font with no typeface draws no glyphs.
        SkFont wFont;
        wFont.setEdging(SkFont::Edging::kSubpixelAntiAlias);
        wFont.setSubpixel(true);
        wFont.setSize(wRadius * 0.18f);
        if ((Window() != nullptr) && (Window()->FontMgr() != nullptr)) {
            wFont.setTypeface(sk_sp<SkTypeface>(Window()->FontMgr()->matchFamilyStyle("Arial", SkFontStyle())));
        }
        SkPaint wNumber;
        wNumber.setAntiAlias(true);
        wNumber.setColor(SK_ColorBLACK);
        for (int wIndex = 1; wIndex <= 12; wIndex++) {
            DrawHourNumber(sCanvas, wIndex, wRadius * 0.64f, wFont, wNumber);
        }

        SkScalar wHourAngle = wHour * 30.f + wMinute * 0.5f + wSecond * (0.5f / 60.f);
        SkScalar wMinuteAngle = wMinute * 6.f + wSecond * 0.1f;
        DrawHand(sCanvas, wHourAngle, wRadius * 0.42f, wRadius * 0.045f, SK_ColorBLACK);
        DrawHand(sCanvas, wMinuteAngle, wRadius * 0.58f, wRadius * 0.032f, SK_ColorBLACK);
        DrawHand(sCanvas, wSecond * 6.f, wRadius * 0.70f, wRadius * 0.016f, wOrange);

        SkPaint wHub;
        wHub.setAntiAlias(true);
        wHub.setColor(wOrange);
        sCanvas->drawCircle(0, 0, wRadius * 0.045f, wHub);

        sCanvas->restore();
    }

    void tClock::onTimer() {
        InvalidateSelf();
    }

}; // end of name space SkUI
