//=============================================================================
// SkDelegateText
/**
 * @page SkKDelegateText
 * @par
 * @par Delegate draw text.
 */
 //! Class ancestor of all classes
//=============================================================================
#include  "../include/SkDelegateText.hpp"
#include  "../include/SkWindow.hpp"



namespace SkUI {

	tDelegateText::tDelegateText() : tClass(),
		m_Format(nullptr),
		m_FontStyle(),
		m_TextHeight(0),
		m_TextWidth(0),
		m_GlyphCount(0),
		m_FontMetrics(),
		m_FontCss(nullptr),
		m_FontName(),
		m_FontColor(),
		m_Zoom(1),
		m_Rect{ 0,0,0,0 },
		m_TextAlign(tTextAlign::none),
		m_VerticalTextAlign(tVerticalTextAlign::none),
		m_FormatString("") {
	}

    tDelegateText::~tDelegateText() {}

	void tDelegateText::SetFormat(tFormatCss* sFormat,SkScalar sZoom) {
		m_Format = sFormat;
		m_Zoom = sZoom;
		tFormatRoot* wFormatRoot = tWindow::Instance()->FormatRoot();
		
		if (m_Format != nullptr) {
			tTextCss* wText = m_Format->Text(wFormatRoot);
			if (wText!=nullptr) {
				m_TextAlign = wText->TextAlign();
				m_VerticalTextAlign = wText->VerticalTextAlign();
			}

			m_FontCss = m_Format->Font(wFormatRoot);

			tInt wWeight = 400;
			tFontStyle wFontStyle = tFontStyle::normal;
			m_FontName = StaticDefaultFontName;

			if (m_FontCss) {
				// A rule with no family leaves the name empty. Keeping that
				// empty string made every text widget report "Font  not found".
				const tString wName = m_FontCss->Name();
				if (wName != "") {
					m_FontName = wName;
				}
				if (m_FontCss->Style() != tFontStyle::notuse) {
					wFontStyle = m_FontCss->Style();
				}
				// WeightInt stays 0 for "bold" and for an omitted weight.
				// 0 used to select Thin, which Roboto actually has.
				wWeight = m_FontCss->CssWeight();
			}

			m_FontColor = SkColor(m_Format->Color().Color());
			
			// Return SKFont tSyle (Complex because SkFontType() is const Expr

			if (wWeight <200) {
				switch (wFontStyle) {
				case SkFormat::tFontStyle::normal:	m_FontStyle = SkFontStyle(SkFontStyle::kThin_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant); break;
				case SkFormat::tFontStyle::italic:  m_FontStyle = SkFontStyle(SkFontStyle::kThin_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kItalic_Slant); break;
				case SkFormat::tFontStyle::oblique: m_FontStyle = SkFontStyle(SkFontStyle::kThin_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kOblique_Slant); break;
				default:
					m_FontStyle = SkFontStyle(SkFontStyle::kThin_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant);
				}
			} else 
			if (wWeight < 300) {
				switch (wFontStyle) {
				case SkFormat::tFontStyle::normal:	m_FontStyle = SkFontStyle(SkFontStyle::kExtraLight_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant); break;
				case SkFormat::tFontStyle::italic:  m_FontStyle = SkFontStyle(SkFontStyle::kExtraLight_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kItalic_Slant); break;
				case SkFormat::tFontStyle::oblique: m_FontStyle = SkFontStyle(SkFontStyle::kExtraLight_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kOblique_Slant); break;
				default:
					m_FontStyle = SkFontStyle(SkFontStyle::kExtraLight_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant);
				}
			} else
			if (wWeight < 400) {
				switch (wFontStyle) {
				case SkFormat::tFontStyle::normal:	m_FontStyle = SkFontStyle(SkFontStyle::kLight_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant); break;
				case SkFormat::tFontStyle::italic:  m_FontStyle = SkFontStyle(SkFontStyle::kLight_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kItalic_Slant); break;
				case SkFormat::tFontStyle::oblique: m_FontStyle = SkFontStyle(SkFontStyle::kLight_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kOblique_Slant); break;
				default:
					m_FontStyle = SkFontStyle(SkFontStyle::kLight_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant);
				}
			} else 
			if (wWeight < 500) {
				switch (wFontStyle) {
				case SkFormat::tFontStyle::normal:	m_FontStyle = SkFontStyle(SkFontStyle::kNormal_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant); break;
				case SkFormat::tFontStyle::italic:  m_FontStyle = SkFontStyle(SkFontStyle::kNormal_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kItalic_Slant); break;
				case SkFormat::tFontStyle::oblique: m_FontStyle = SkFontStyle(SkFontStyle::kNormal_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kOblique_Slant); break;
				default:
					m_FontStyle = SkFontStyle(SkFontStyle::kNormal_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant);
				}
			}
			else
			if (wWeight < 600) {
				switch (wFontStyle) {
				case SkFormat::tFontStyle::normal:	m_FontStyle = SkFontStyle(SkFontStyle::kMedium_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant); break;
				case SkFormat::tFontStyle::italic:  m_FontStyle = SkFontStyle(SkFontStyle::kMedium_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kItalic_Slant); break;
				case SkFormat::tFontStyle::oblique: m_FontStyle = SkFontStyle(SkFontStyle::kMedium_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kOblique_Slant); break;
				default:
					m_FontStyle = SkFontStyle(SkFontStyle::kMedium_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant);
				}
			}
			else
			if (wWeight < 700) {
				switch (wFontStyle) {
				case SkFormat::tFontStyle::normal:	m_FontStyle = SkFontStyle(SkFontStyle::kSemiBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant); break;
				case SkFormat::tFontStyle::italic:  m_FontStyle = SkFontStyle(SkFontStyle::kSemiBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kItalic_Slant); break;
				case SkFormat::tFontStyle::oblique: m_FontStyle = SkFontStyle(SkFontStyle::kSemiBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kOblique_Slant); break;
				default:
					m_FontStyle = SkFontStyle(SkFontStyle::kSemiBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant);
				}
			}
			else
			if (wWeight < 800) {
				switch (wFontStyle) {
				case SkFormat::tFontStyle::normal:	m_FontStyle = SkFontStyle(SkFontStyle::kBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant); break;
				case SkFormat::tFontStyle::italic:  m_FontStyle = SkFontStyle(SkFontStyle::kBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kItalic_Slant); break;
				case SkFormat::tFontStyle::oblique: m_FontStyle = SkFontStyle(SkFontStyle::kBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kOblique_Slant); break;
				default:
					m_FontStyle = SkFontStyle(SkFontStyle::kBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant);
				}
			}
			else 
			if (wWeight <900) {
				switch (wFontStyle) {
				case SkFormat::tFontStyle::normal:	m_FontStyle = SkFontStyle(SkFontStyle::kExtraBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant); break;
				case SkFormat::tFontStyle::italic:  m_FontStyle = SkFontStyle(SkFontStyle::kExtraBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kItalic_Slant); break;
				case SkFormat::tFontStyle::oblique: m_FontStyle = SkFontStyle(SkFontStyle::kExtraBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kOblique_Slant); break;
				default:
					m_FontStyle = SkFontStyle(SkFontStyle::kExtraBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant);
				}
			} else
			if (wWeight < 1000) {
				switch (wFontStyle) {
				case SkFormat::tFontStyle::normal:	m_FontStyle = SkFontStyle(SkFontStyle::kBlack_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant); break;
				case SkFormat::tFontStyle::italic:  m_FontStyle = SkFontStyle(SkFontStyle::kBlack_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kItalic_Slant); break;
				case SkFormat::tFontStyle::oblique: m_FontStyle = SkFontStyle(SkFontStyle::kBlack_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kOblique_Slant); break;
				default:
					m_FontStyle = SkFontStyle(SkFontStyle::kBlack_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant);
				}
			}
			else {
				switch (wFontStyle) {
				case SkFormat::tFontStyle::normal:	m_FontStyle = SkFontStyle(SkFontStyle::kExtraBlack_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant); break;
				case SkFormat::tFontStyle::italic:  m_FontStyle = SkFontStyle(SkFontStyle::kExtraBlack_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kItalic_Slant); break;
				case SkFormat::tFontStyle::oblique: m_FontStyle = SkFontStyle(SkFontStyle::kExtraBlack_Weight, SkFontStyle::kNormal_Width, SkFontStyle::Slant::kOblique_Slant); break;
				default:
					m_FontStyle = SkFontStyle(SkFontStyle::kExtraBlack_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant);
				}
			}

			m_TypeFace = sk_sp<SkTypeface>(tWindow::Instance()->FontMgr()->matchFamilyStyle(m_FontName.c_str(), m_FontStyle));
            if (m_TypeFace.get()==nullptr) {
                cout << "Font " << m_FontName << " not found " << endl;
                m_TypeFace = sk_sp<SkTypeface>(tWindow::Instance()->FontMgr()->matchFamilyStyle("Arial", m_FontStyle));
            }
            if (m_TypeFace.get()==nullptr) {
                // No Arial either (browser build with its own font files): the
                // manager's default face keeps the text visible.
                m_TypeFace = tWindow::Instance()->FontMgr()->legacyMakeTypeface(nullptr, m_FontStyle);
            }
            
            }
	}

	void tDelegateText::SetFont(tString sName) {
		m_TypeFace = sk_sp<SkTypeface>(tWindow::Instance()->FontMgr()->matchFamilyStyle(sName.c_str(), m_FontStyle));
 	}


	void tDelegateText::Rect(SkRect sRect) { m_Rect = sRect; }
	SkRect tDelegateText::Rect() {	return(m_Rect);	}

	SkPoint tDelegateText::ReturnPosition() {
		SkPoint wPoint;
		// Aligne le texte horizontal =========================
		switch (m_TextAlign) {
		default:
		case tTextAlign::left:
			wPoint.fX = m_Rect.fLeft;
			break;
		case tTextAlign::right:
			wPoint.fX = m_Rect.fRight - m_TextWidth;
			break;
		case tTextAlign::center:
			wPoint.fX = m_Rect.fLeft + (m_Rect.fRight - m_Rect.fLeft) / 2 - m_TextWidth / 2;
			break;
		}
		// Aligne le texte vertical ===========================
		switch (m_VerticalTextAlign) {
		case tVerticalTextAlign::text_top:
			wPoint.fY = m_Rect.fTop + m_TextHeight - m_FontMetrics.fDescent;
			break;
		case tVerticalTextAlign::text_bottom:
			wPoint.fY = m_Rect.fBottom - m_TextHeight - m_FontMetrics.fDescent;
			break;
		case tVerticalTextAlign::middle:
		default:
			wPoint.fY = m_Rect.fTop + (m_Rect.fBottom - m_Rect.fTop) / 2 + m_TextHeight / 2 - m_FontMetrics.fDescent;
			break;
		}

		return(wPoint);
	}

	SkScalar tDelegateText::FontSize() { 
		if (m_FontCss) return(m_FontCss->Size().Points() * m_Zoom);
		return(tUnitCss(14, tUnitMetrics::points).Points() * m_Zoom);
	}

	SkScalar tDelegateText::TextWidth() { return m_TextWidth; }

	SkScalar tDelegateText::TextHeight() {
		if (m_TextHeight > 0) return m_TextHeight;
		return FontSize();
	}


	void tDelegateText::GetTextRunAdvances(tString sString,SkScalar* sCharWidthTables,SkScalar& sSize, SkPaint* sPaint) {
	
		SkFont wSrcFont(m_TypeFace, FontSize());
		wSrcFont.setEdging(SkFont::Edging::kSubpixelAntiAlias);
		wSrcFont.setSubpixel(true);

		const char* wUtf8Char = sString.c_str();
		size_t wUtf8Length = sString.length();


		m_GlyphCount = wSrcFont.countText(wUtf8Char, wUtf8Length, SkTextEncoding::kUTF8);
		if (m_GlyphCount == 0) {
			return;
		}

		std::unique_ptr<SkGlyphID[]> wGlyphs(new SkGlyphID[m_GlyphCount]);
		wSrcFont.textToGlyphs(wUtf8Char, wUtf8Length, SkTextEncoding::kUTF8,
			SkSpan<SkGlyphID>(wGlyphs.get(), m_GlyphCount));


		std::unique_ptr<SkScalar[]> wWidth(new SkScalar[m_GlyphCount]);
		wSrcFont.getWidthsBounds(SkSpan<const SkGlyphID>(wGlyphs.get(), m_GlyphCount),
			SkSpan<SkScalar>(wWidth.get(), m_GlyphCount), {}, sPaint);
		sSize = 0;
		for (tSize i = 0; i < m_GlyphCount; i++) {
			if (sCharWidthTables != nullptr) {
				*sCharWidthTables = wWidth[i];
				sCharWidthTables++;
			}
			sSize += wWidth[i];
		}
		wSrcFont.getMetrics(&m_FontMetrics);
		m_TextHeight = -(m_FontMetrics.fAscent) + m_FontMetrics.fDescent;
		m_TextWidth = sSize;
	}

	void tDelegateText::DrawText(SkCanvas* sCanvas, tString sString, SkPaint* sPaint) {
		
		SkPoint wPoint = ReturnPosition();
		SkTextBlobBuilderRunHandler wBuilder(sString.c_str(), wPoint);

        SkFont wSrcFont(m_TypeFace, SkScalar(FontSize()));
		wSrcFont.setEdging(SkFont::Edging::kSubpixelAntiAlias);
		wSrcFont.setSubpixel(true);
		
		const char* wUtf8Char = sString.c_str();
		size_t wUtf8Bytes = size(sString);

		std::unique_ptr<SkShaper::BiDiRunIterator> wBidi(
			SkShaper::MakeBiDiRunIterator(wUtf8Char, wUtf8Bytes, 0xfe));
		if (!wBidi) {
			return;
		}

		std::unique_ptr<SkShaper::LanguageRunIterator> wLanguageIterator(
			SkShaper::MakeStdLanguageRunIterator(wUtf8Char, wUtf8Bytes));
		if (!wLanguageIterator) {
			return;
		}

		SkFourByteTag undeterminedScript = SkSetFourByteTag('Z', 'y', 'y', 'y');
		std::unique_ptr<SkShaper::ScriptRunIterator> wScript(
			SkShaper::MakeScriptRunIterator(wUtf8Char, wUtf8Bytes, undeterminedScript));
		if (!wScript) {
			return;
		}

		std::unique_ptr<SkShaper::FontRunIterator> wFontIterator(
			SkShaper::MakeFontMgrRunIterator(wUtf8Char, wUtf8Bytes, wSrcFont, tWindow::Instance()->FontMgr(),
				m_FontName.c_str(), SkFontStyle::Bold(), &*wLanguageIterator));
		if (!wFontIterator) {
			return;
		}
		std::unique_ptr<SkShaper> wShaper;
		wShaper = SkShaper::Make();
		wShaper->shape(wUtf8Char, wUtf8Bytes, *wFontIterator, *wBidi, *wScript, *wLanguageIterator, 2000, &wBuilder);

		SkPaint wPaint;
		wPaint.setStyle(SkPaint::kFill_Style);
		wPaint.setColor(m_FontColor);

		wPaint.setDither(true);
		
        sk_sp<SkTextBlob> wTextBlob = wBuilder.makeBlob();
		sCanvas->drawTextBlob(wTextBlob, 0, m_FontMetrics.fAscent, wPaint);

		/*
		SkPaint wPaint;
		if (sPaint!=nullptr) {
			wPaint = *sPaint;
		}

		SkFont wSrcFont(m_TypeFace, FontSize());
		wSrcFont.setEdging(SkFont::Edging::kSubpixelAntiAlias);
		wSrcFont.setSubpixel(true);

		const char* wUtf8 = sString.c_str();
		size_t wUtf8Bytes = sString.length();
		//wSrcFont.textToGlyphs(wUtf8, wUtf8Bytes, SkTextEncoding::kUTF8, 0, 0);
		

		wPaint.setStyle(SkPaint::kFill_Style);
		wPaint.setColor(m_FontColor);
	
		wPaint.setDither(true);
		SkPoint wPoint=ReturnPosition();
		sCanvas->drawSimpleText(wUtf8, wUtf8Bytes, SkTextEncoding::kUTF8, wPoint.x(), wPoint.y(), wSrcFont, wPaint);
		*/
	}

}; // end of NameSpace
