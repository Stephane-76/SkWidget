
//=============================================================================
// SKWidget Font
/**
 * @page SkFontWidget
 * @par
 * @par SkFontWidget for modify Text
 */
 //! Class ancestor of all classes
//=============================================================================

#include "../include/SkFontList.hpp"
#include "../include/SkWindow.hpp"

namespace SkUI {

    static SkScalar drawString(SkCanvas* canvas, const SkString& text, SkScalar x,
        SkScalar y, const SkFont& font) {
        canvas->drawString(text.c_str(), x, y, font, SkPaint());
        return x + font.measureText(text.c_str(), text.size(), SkTextEncoding::kUTF8);
    }

    static SkScalar drawCharacter(SkCanvas* canvas, uint32_t character, SkScalar x,
        SkScalar y, const SkFont& origFont, SkFontMgr* fm,
        const char* fontName, const char* bcp47[], int bcp47Count,
        const SkFontStyle& fontStyle) {
        SkFont font = origFont;
        // find typeface containing the requested character and draw it
        SkString ch;
        ch.appendUnichar(character);
        sk_sp<SkTypeface> typeface(fm->matchFamilyStyleCharacter(fontName, fontStyle,
            bcp47, bcp47Count, character));
        font.setTypeface(typeface);
        x = drawString(canvas, ch, x, y, font) + 20;

        if (nullptr == typeface) {
            return x;
        }

        // repeat the process, but this time use the family name of the typeface
        // from the first pass.  This emulates the behavior in Blink where it
        // it expects to get the same glyph when following this pattern.
        SkString familyName;
        typeface->getFamilyName(&familyName);
        font.setTypeface(fm->legacyMakeTypeface(familyName.c_str(), typeface->fontStyle()));
        return drawString(canvas, ch, x, y, font) + 20;
    }


    // limit this just so we don't take too long to draw
#define MAX_FAMILIES    50


    static const char* zh = "zh";
    static const char* ja = "ja";


    tFontWidget::tFontWidget() : tWidget() {
        SkGraphics::SetFontCacheLimit(16 * 1024 * 1024);
        
    }

    tFontWidget::tFontWidget(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) : SkUI::tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable)  {
        SkGraphics::SetFontCacheLimit(16 * 1024 * 1024);
    }

    tFontWidget::~tFontWidget() {}

    tString tFontWidget::InternalClass() { return("font"); }
    
    void tFontWidget::ApplyFormat() {
        tWidget::ApplyFormat();
        //if (m_Format != nullptr) m_DelegateText.SetFormat(m_Format, m_Zoom);
    };

    void tFontWidget::onPaint(SkCanvas* sCanvas) {
        tWidget::onPaint(sCanvas);
        SkRect wLocalBouds=m_DelegateCss.PaddingRect();
        sCanvas->clipRRect(*m_DelegateCss.Inner());
        /*
        SkPaint wPaint;
        wPaint.setColor(t_Color::Azure);
        sCanvas->drawRect(wLocalBouds, wPaint);
        */

        SkFont font;
        font.setEdging(SkFont::Edging::kSubpixelAntiAlias);
        font.setSubpixel(true);
        font.setSize(17* Zoom());

        sk_sp<SkFontMgr> wFontMgr=tWindow::Instance()->FontMgr();

        int count = min(wFontMgr.get()->countFamilies(), MAX_FAMILIES);
        SkScalar x = wLocalBouds.fLeft;
        SkScalar y = wLocalBouds.fTop;

        for (int i = 0; i < count; ++i) {
            SkString familyName;
            wFontMgr.get()->getFamilyName(i, &familyName);
            font.setTypeface(nullptr);
            drawString(sCanvas, familyName, x, y, font);

            SkScalar x = wLocalBouds.fLeft+220;

            sk_sp<SkFontStyleSet> set(wFontMgr.get()->createStyleSet(i));
            for (int j = 0; j < set->count(); ++j) {
                SkString sname;
                SkFontStyle fs;
                set->getStyle(j, &fs, &sname);
                sname.appendf(" [%d %d %d]", fs.weight(), fs.width(), fs.slant());

                font.setTypeface(sk_sp<SkTypeface>(set->createTypeface(j)));
                x = drawString(sCanvas, sname, x, y, font) + 20;

                // check to see that we get different glyphs in japanese and chinese
                x = drawCharacter(sCanvas, 0x5203, x, y, font, wFontMgr.get(), familyName.c_str(), &zh, 1, fs);
                x = drawCharacter(sCanvas, 0x5203, x, y, font, wFontMgr.get(), familyName.c_str(), &ja, 1, fs);
                // check that emoji characters are found
                x = drawCharacter(sCanvas, 0x1f601, x, y, font, wFontMgr.get(), familyName.c_str(), nullptr, 0, fs);
            }
            y += 24 * Zoom();
            if (y > wLocalBouds.fBottom) break;
        }
    }

}; // end of namsspace SkUI
