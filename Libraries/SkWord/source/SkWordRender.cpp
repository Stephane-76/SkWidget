//=============================================================================
// SkWordRender (for rendering with SKIA)
//=============================================================================
#include "../include/SkWordRender.hpp"
#include "../include/SkWordUndo.hpp"
#include "../include/SkWordApi.hpp"
#include "../include/SkWordXML.hpp"

#include <SkWindow.hpp>

#include <cmath>
#include <map>
#include <utility>
#include <vector>

namespace SkWord {

	static SkFont MakeRunFont(sk_sp<SkTypeface> sFace, SkScalar sSize) {
		SkFont wFont(std::move(sFace), sSize);
		wFont.setEdging(SkFont::Edging::kSubpixelAntiAlias);
		wFont.setSubpixel(true);
		return(wFont);
	}

	static SkGlyphID GlyphOf(const SkFont& sFont, t16Char sChar) {
		SkGlyphID wGlyph = 0;
		sFont.textToGlyphs(&sChar, sizeof(t16Char), SkTextEncoding::kUTF16, SkSpan<SkGlyphID>(&wGlyph, 1));
		return(wGlyph);
	}

	// Al Bayan and other Arabic faces have no Latin. Glyph 0 is the empty box.
	// Ask the font manager for a face that actually contains the character.
	static sk_sp<SkTypeface> FallbackFace(tWordFormat* sFormat, t16Char sChar) {
		static std::map<std::pair<uint32_t, t16Char>, sk_sp<SkTypeface>> wCache;
		if ((sFormat == nullptr) || (sFormat->TypeFace() == nullptr) || (sFormat->FontMgr() == nullptr)) {
			return(nullptr);
		}
		std::pair<uint32_t, t16Char> wKey(sFormat->TypeFace()->uniqueID(), sChar);
		std::map<std::pair<uint32_t, t16Char>, sk_sp<SkTypeface>>::iterator wFound = wCache.find(wKey);
		if (wFound != wCache.end()) {
			return(wFound->second);
		}
		sk_sp<SkTypeface> wFace(sFormat->FontMgr()->matchFamilyStyleCharacter(
			sFormat->FontName().c_str(), sFormat->FontStyleSkia(), nullptr, 0, SkUnichar(sChar)));
		if (wFace != nullptr) {
			SkFont wProbe = MakeRunFont(wFace, 12);
			if (GlyphOf(wProbe, sChar) == 0) {
				wFace.reset();
			}
		}
		wCache.emplace(wKey, wFace);
		return(wFace);
	}

	// The run's face when it has the glyph. A fallback face when it does not.
	static sk_sp<SkTypeface> FaceForChar(tWordFormat* sFormat, const SkFont& sPrimary, t16Char sChar) {
		if (sFormat == nullptr) {
			return(nullptr);
		}
		if ((GlyphOf(sPrimary, sChar) != 0) || (sChar == u' ') || (sChar == u'\t')) {
			return(sFormat->TypeFace());
		}
		sk_sp<SkTypeface> wFallback = FallbackFace(sFormat, sChar);
		if (wFallback != nullptr) {
			return(wFallback);
		}
		return(sFormat->TypeFace());
	}

	// A tab stops every Cst_TabSpaces spaces of the run's font.
	static const tInt Cst_TabSpaces = 4;

	// SkRenderRun ============================================================
	tRenderRun::tRenderRun(tRun* sRun, tRenderLine* sRenderLine, SkScalar sPosX) : tClass(),
		m_Run(sRun),
		m_RenderLine(sRenderLine),
		m_FontMetrics(),
		m_PosX(sPosX),
		m_TextWidth(-1),
		m_TextHeight(-1),
		m_TabStop(0) {}

	tRenderRun::tRenderRun(const tRenderRun& sRun) : tClass(sRun),
		m_Run(sRun.m_Run),
		m_RenderLine(sRun.m_RenderLine),
		m_CharSize(sRun.m_CharSize),
		m_FontMetrics(sRun.m_FontMetrics),
		m_PosX(sRun.m_PosX),
		m_TextWidth(sRun.m_TextWidth),
		m_TextHeight(sRun.m_TextHeight),
		m_TabStop(sRun.m_TabStop) {
	}


	tRenderRun::~tRenderRun() {
	}

	void tRenderRun::TextHeight(SkScalar sTextHeight) { m_TextHeight = sTextHeight; };
	SkScalar tRenderRun::TextHeight() { return(m_TextHeight); }

	SkScalar tRenderRun::TextWidth() { return(m_TextWidth); }

	SkScalar tRenderRun::TextWidthPos(tSize sPos) {
		SkScalar wWidth=0;
		for (tSize wIndex = 0; wIndex < sPos; wIndex++) {
			wWidth += m_CharSize[wIndex];
		}
		return(wWidth);
	}

	void tRenderRun::FontMetrics(SkFontMetrics sFontMetrics) { m_FontMetrics = sFontMetrics; }
	SkFontMetrics tRenderRun::FontMetrics() { return(m_FontMetrics); }

	SkScalar tRenderRun::RelativePosX() { return(m_PosX + m_RenderLine->RelativePosX()); }
	SkScalar tRenderRun::RelativePosY() { return(m_RenderLine->RelativePosY()); }


	tSize tRenderRun::Size() {
		return(m_Run->Size());
	};

	SkScalar tRenderRun::CharSize(tSize sPos) {
		if (sPos < m_CharSize.size()) {
			return(m_CharSize[sPos]);
		}
		return(0);
	}

	tRun* tRenderRun::Run() {
		return(m_Run);
	}


	void tRenderRun::TextAdvances(SkPaint* sPaint, SkScalar sZoom) {
		tRun* wRun = m_Run;
		assert(wRun != nullptr);
		tWordFormat* wWordFormat = wRun->WordFormat();
		assert(wWordFormat != nullptr);

		SkScalar wSize = wWordFormat->FontSize().Points() * sZoom;
		SkFont wSrcFont = MakeRunFont(wWordFormat->TypeFace(), wSize);

		t16String wUtf16 = wRun->String();

		m_TextWidth = 0;
		m_CharSize.clear();
		// One advance per code unit, so the caret stays on the character.
		// A missing glyph is measured on the fallback face that will draw it.
		for (tSize wIndex = 0; wIndex < wUtf16.length(); wIndex++) {
			sk_sp<SkTypeface> wFace = FaceForChar(wWordFormat, wSrcFont, wUtf16[wIndex]);
			SkFont wFont = MakeRunFont(wFace, wSize);
			SkGlyphID wGlyph = GlyphOf(wFont, wUtf16[wIndex]);
			SkScalar wAdvance = 0;
			wFont.getWidthsBounds(SkSpan<const SkGlyphID>(&wGlyph, 1), SkSpan<SkScalar>(&wAdvance, 1), {}, sPaint);
			m_CharSize.push_back(wAdvance);
			m_TextWidth += wAdvance;
		}
		wSrcFont.getMetrics(&m_FontMetrics);
		// Total Heiht
		m_TextHeight = -(m_FontMetrics.fAscent) + m_FontMetrics.fDescent + m_FontMetrics.fLeading;
		// A tab has no glyph of its own: its width depends on where it falls on
		// the line. The tab stops are a few spaces apart (see TabAdvance).
		m_TabStop = 0;
		if (wRun->TypeRun() == tTypeRun::Tab) {
			SkGlyphID wSpaceGlyph = GlyphOf(wSrcFont, u' ');
			SkScalar wSpaceAdvance = 0;
			wSrcFont.getWidthsBounds(SkSpan<const SkGlyphID>(&wSpaceGlyph, 1), SkSpan<SkScalar>(&wSpaceAdvance, 1), {}, sPaint);
			m_TabStop = wSpaceAdvance * SkScalar(Cst_TabSpaces);
		}
	}

	void tRenderRun::TabAdvance(SkScalar sOffsetX) {
		if ((m_Run == nullptr) || (m_Run->TypeRun() != tTypeRun::Tab) || (m_TabStop <= 0) || m_CharSize.empty()) {
			return;
		}
		// Advance to the next tab stop. A caret already on a stop (or a hair
		// before it) moves to the following one, so a tab is never invisible.
		if (sOffsetX < 0) {
			sOffsetX = 0;
		}
		SkScalar wWidth = m_TabStop - SkScalar(std::fmod(sOffsetX, m_TabStop));
		if (wWidth < 0.5f) {
			wWidth += m_TabStop;
		}
		m_CharSize[0] = wWidth;
		m_TextWidth = wWidth;
	}

	void tRenderRun::Draw(SkCanvas* sCanvas, SkPaint* sPaint, SkScalar sZoom) {
		// Get Line FontMetrics
		SkFontMetrics wFontMetrics(m_RenderLine->FontMetrics());
		assert(m_Run != nullptr);
		tWordFormat* wWordFormat = m_Run->WordFormat();
		assert(wWordFormat != nullptr);

		SkPaint wPaint;
		if (sPaint != nullptr) {
			wPaint = *sPaint;
		}

		assert(wWordFormat != nullptr);

		SkScalar wSize = wWordFormat->FontSize().Points() * sZoom;
		SkFont wSrcFont = MakeRunFont(wWordFormat->TypeFace(), wSize);

		wPaint.setDither(true);
		switch (m_Run->TypeRun()) {
		case tTypeRun::Word: {
#ifdef DebugDrawFont
			SkRect wRectFont;
			const tInt wL = 3;
			wRectFont.fLeft = RelativePosX() - wL;
			wRectFont.fRight = RelativePosX() + wL;
			wRectFont.fTop = RelativePosY() - wL;
			wRectFont.fBottom = RelativePosY() + wL;
			sCanvas->drawRect(wRectFont, wPaint);

			SkScalar wPosX = m_PosX;
			wPaint.setStyle(SkPaint::kStroke_Style);
			wPaint.setColor(t_Color::Black);
			wPaint.setStrokeWidth(1);
			for (tInt wChar = 0; wChar < m_CharSize.size(); wChar++) {
				SkRect wRect = DebugDraw(wChar);
				sCanvas->drawRect(wRect, wPaint);
			}

			SkPathBuilder wPath;
			wPath.moveTo(RelativePosX(), RelativePosY() - wFontMetrics.fAscent);
			wPath.lineTo(RelativePosX() + m_TextWidth, RelativePosY() - wFontMetrics.fAscent);
			wPaint.setStyle(SkPaint::kStroke_Style);
			wPaint.setColor(t_Color::Red);
			wPaint.setStrokeWidth(1);
			wPath.close();
			sCanvas->drawPath(wPath.snapshot(), wPaint);

			SkPathBuilder wPathDescent;
			wPathDescent.moveTo(RelativePosX(), RelativePosY() + -wFontMetrics.fAscent + wFontMetrics.fDescent);
			wPathDescent.lineTo(RelativePosX() + m_TextWidth, RelativePosY() - wFontMetrics.fAscent + wFontMetrics.fDescent);
			wPaint.setColor(t_Color::Blue);
			wPathDescent.close();
			sCanvas->drawPath(wPathDescent.snapshot(), wPaint);

			if (m_FontMetrics.fLeading != 0) {
				SkScalar wTextHeight = -(wFontMetrics.fAscent) + wFontMetrics.fDescent + wFontMetrics.fLeading;
				SkPathBuilder wPathTextHeight;
				wPathTextHeight.moveTo(RelativePosX(), RelativePosY() + wTextHeight);
				wPathTextHeight.lineTo(RelativePosX() + m_TextWidth, RelativePosY() + wTextHeight);
				wPaint.setColor(t_Color::Green);
				wPathTextHeight.close();
				sCanvas->drawPath(wPathTextHeight.snapshot(), wPaint);
			}
#endif
			t16String wUtf16 = m_Run->String();

			wPaint.setStyle(SkPaint::kFill_Style);
			wPaint.setColor(wWordFormat->FontColor());
			// Consecutive characters that share a face are one draw, so a run of
			// missing Latin stays in the fallback instead of empty boxes.
			SkScalar wX = RelativePosX();
			SkScalar wBaseline = RelativePosY() - wFontMetrics.fAscent;
			tSize wIndex = 0;
			while (wIndex < wUtf16.length()) {
				sk_sp<SkTypeface> wFace = FaceForChar(wWordFormat, wSrcFont, wUtf16[wIndex]);
				tSize wEnd = wIndex + 1;
				while ((wEnd < wUtf16.length()) && (FaceForChar(wWordFormat, wSrcFont, wUtf16[wEnd]).get() == wFace.get())) {
					wEnd++;
				}
				SkFont wFont = MakeRunFont(wFace, wSize);
				size_t wBytes = sizeof(t16Char) * (wEnd - wIndex);
				sCanvas->drawSimpleText(wUtf16.c_str() + wIndex, wBytes, SkTextEncoding::kUTF16, wX, wBaseline, wFont, wPaint);
				for (tSize wChar = wIndex; wChar < wEnd; wChar++) {
					if (wChar < m_CharSize.size()) {
						wX += m_CharSize[wChar];
					}
				}
				wIndex = wEnd;
			}
			if (wWordFormat->Underline() && (m_TextWidth > 0)) {
				SkPaint wLine;
				wLine.setAntiAlias(true);
				wLine.setColor(wWordFormat->FontColor());
				wLine.setStyle(SkPaint::kStroke_Style);
				SkScalar wThickness = wSrcFont.getSize() * 0.06f;
				if (wThickness < 1) wThickness = 1;
				wLine.setStrokeWidth(wThickness);
				// drawSimpleText uses this Y as the baseline. The stroke sits just under it.
				SkScalar wY = RelativePosY() - wFontMetrics.fAscent + wThickness * 2;
				sCanvas->drawLine(RelativePosX(), wY, RelativePosX() + m_TextWidth, wY, wLine);
			}
			if (wWordFormat->Strike() && (m_TextWidth > 0)) {
				SkPaint wLine;
				wLine.setAntiAlias(true);
				wLine.setColor(wWordFormat->FontColor());
				wLine.setStyle(SkPaint::kStroke_Style);
				SkScalar wThickness = wSrcFont.getSize() * 0.06f;
				if (wThickness < 1) wThickness = 1;
				wLine.setStrokeWidth(wThickness);
				// fAscent is negative. A third of it above the baseline crosses the x-height.
				SkScalar wBaseline = RelativePosY() - wFontMetrics.fAscent;
				SkScalar wY = wBaseline + wFontMetrics.fAscent * 0.35f;
				sCanvas->drawLine(RelativePosX(), wY, RelativePosX() + m_TextWidth, wY, wLine);
			}
			break;
		}
		case tTypeRun::Return: {
#ifdef DebugDrawFont
			tString wUtf8 = "#";
			t16String wUtf16 = Utf8ToUtf16(wUtf8);

			const t16Char* wUtf16Char = wUtf16.c_str(); // wRun->String().c_str();
			size_t wUtf16Length = sizeof(t16Char) * wUtf16.length(); // wRun->String().length();
			// Same baseline as the words of the line: a smaller run on a taller
			// line would otherwise draw its marker above the text.
			sCanvas->drawSimpleText(wUtf16Char, wUtf16Length, SkTextEncoding::kUTF16, RelativePosX(), RelativePosY() - wFontMetrics.fAscent, wSrcFont, wPaint);
#endif
			break;
		}
		case tTypeRun::EndOfText: {
#ifdef DebugDrawFont
			tString wUtf8 = "$";
			t16String wUtf16 = Utf8ToUtf16(wUtf8);

			const t16Char* wUtf16Char = wUtf16.c_str(); // wRun->String().c_str();
			size_t wUtf16Length = sizeof(t16Char) * wUtf16.length(); // wRun->String().length();
			sCanvas->drawSimpleText(wUtf16Char, wUtf16Length, SkTextEncoding::kUTF16, RelativePosX(), RelativePosY() - wFontMetrics.fAscent, wSrcFont, wPaint);
#endif
			break;
		}
		default:
			break;
		}
	}

#ifdef DebugDrawFont
	SkRect SkRenderRun::DebugDraw(tInt sCharPos) {
		SkRect wRect{ 0,0,0,0 };
		if (sCharPos >= m_CharSize.size()) return(wRect);
		// Get Line FontMetrics
		SkFontMetrics wFontMetrics(m_RenderLine->FontMetrics());

		SkScalar sLeft = RelativePosX();

		for (tInt sChar = 0; sChar < sCharPos; sChar++) sLeft += m_CharSize[sChar];

		wRect.fTop = RelativePosY() - wFontMetrics.fAscent - m_FontMetrics.fDescent - m_FontMetrics.fBottom;
		wRect.fLeft = sLeft;
		wRect.fBottom = RelativePosY() + -wFontMetrics.fAscent;
		wRect.fRight = sLeft + m_CharSize[sCharPos];
		return(wRect);
	}
#endif

	// SkRenderLine ==============================================================
	tRenderLine::tRenderLine(tRenderParagraph* sRenderParagraph, SkScalar sPosY) : tClass(),
		m_RenderParagraph(sRenderParagraph),
		m_PosY(sPosY),
		m_Height(0),
		m_FontMetrics() {}

	tRenderLine::tRenderLine(const tRenderLine& sRenderLine) : tClass(sRenderLine),
		m_RenderParagraph(sRenderLine.m_RenderParagraph),
		m_PosY(sRenderLine.m_PosY),
		m_Height(sRenderLine.m_Height),
		m_FontMetrics(sRenderLine.m_FontMetrics),
		m_RenderRunVector(sRenderLine.m_RenderRunVector) {}

	tRenderLine::~tRenderLine() {
		m_RenderRunVector.clear();
	}

	void tRenderLine::Height(SkScalar sHeight) { m_Height = sHeight; }
	SkScalar tRenderLine::Height() { return(m_Height); }

	SkScalar tRenderLine::PosY() { return(m_PosY); }

	SkScalar tRenderLine::RelativePosX() {
		return(m_RenderParagraph->PosX());
	}
	SkScalar tRenderLine::RelativePosY() {
		return(m_PosY + m_RenderParagraph->PosY());
	}

	void tRenderLine::FontMetrics(SkFontMetrics sFontMetrics) {
		m_FontMetrics = sFontMetrics;
	}
	SkFontMetrics tRenderLine::FontMetrics() { return(m_FontMetrics); }

	tSize tRenderLine::Size() { return(m_RenderRunVector.size()); }

	tRenderRun* tRenderLine::LastRenderRun() {
		if (m_RenderRunVector.empty()) return(nullptr);
		return(&m_RenderRunVector[m_RenderRunVector.size() - 1]);
	}
	tRenderRun* tRenderLine::FirstRenderRun() {
		if (m_RenderRunVector.empty()) return(nullptr);
		return(&m_RenderRunVector[0]);
	}

	tRenderRun* tRenderLine::AddRenderRun(tRenderRun sRenderRun) {
		m_RenderRunVector.push_back(sRenderRun);
		return(&m_RenderRunVector[m_RenderRunVector.size() - 1]);
	}

	void tRenderLine::Draw(SkCanvas* sCanvas, SkPaint* sPaint, SkScalar sZoom) {
		for (auto& wRenderRun : m_RenderRunVector) {
			wRenderRun.Draw(sCanvas, sPaint, sZoom);
		}
	}

	tBool  tRenderLine::SetRenderCursorByPosition(SkScalar sX, tRenderCursorWord& sRenderCursor) {
		sRenderCursor.m_RenderRun = 0;
		// A click in the gap before a centered or right-aligned line starts it.
		if (!m_RenderRunVector.empty() && (sX < m_RenderRunVector[0].RelativePosX())) {
			sRenderCursor.m_Char = 0;
			return(true);
		}
		for (auto& wRenderRun : m_RenderRunVector) {
#ifdef _DEBUG
			t16String wString = wRenderRun.Run()->String();
#endif
			if ((sX >= wRenderRun.RelativePosX()) && (sX <= wRenderRun.RelativePosX() + wRenderRun.m_TextWidth)) {
				SkScalar wCharPosX = 0;
				sRenderCursor.m_Char = 0;
				for (auto wSize : wRenderRun.m_CharSize) {
					if (sX <= wRenderRun.RelativePosX() + wCharPosX + wSize) return(true);
					wCharPosX += wSize;
					sRenderCursor.m_Char++;
				}
			}
			sRenderCursor.m_RenderRun++;
		}
		// If Nothing last
		sRenderCursor.m_RenderRun = tInt(m_RenderRunVector.size()) - 1;
		sRenderCursor.m_Char = tInt(LastRenderRun()->Size()) - 1;
		return(true);
	}

	tBool  tRenderLine::SetRenderCursorByCursor(tCursorWord sCursor, tRenderCursorWord& sRenderCursor) {
		sRenderCursor.m_RenderRun = 0;
		tCursorIndex wRunIndex = 0;
		tRun* wRun = sCursor.Run();
		for (auto& wRenderRun : m_RenderRunVector) {
			if (wRenderRun.Run() == wRun) {
				sRenderCursor.m_RenderRun = wRunIndex;
				sRenderCursor.m_Char = sCursor.m_Char;
				return(true);
			}
			wRunIndex++;
		}
		return(false);
	}


#ifdef checkword
	void tRenderLine::Check() {
		for (auto& wRun : m_RenderRunVector) {
			/* Verify existence of Run */
			tCursorIndex wNumRun=m_RenderParagraph->Paragraph()->RunIndex(wRun.m_Run);
			assert(wNumRun != -1);
		}
	}
#endif

	// SkRenderParagraph ======================================================
	tRenderParagraph::tRenderParagraph(tParagraph* sParagraph) : tClass(),
		m_Paragraph(sParagraph),
		m_PosX(0),
		m_PosY(0),
		m_Rect() {}

	tRenderParagraph::~tRenderParagraph() {
		Clear();
	}

	void tRenderParagraph::Clear() {
		for (auto wRenderLine : m_RenderLineVector) {
			delete(wRenderLine);
		}
		m_RenderLineVector.clear();
	};


	tSize tRenderParagraph::Size() { return(m_RenderLineVector.size()); }

	tParagraph* tRenderParagraph::Paragraph() { return(m_Paragraph); }

	tRenderLine* tRenderParagraph::RenderLine(tSize sRenderLine) {
		if ((sRenderLine >= 0) && (sRenderLine < m_RenderLineVector.size())) {
			return(m_RenderLineVector[sRenderLine]);
		}
		return(nullptr);
	}

	tRenderRun* tRenderParagraph::RenderRun(tSize sRenderLine, tSize sRenderRun) {
		assert((sRenderLine >= 0) && (sRenderLine < m_RenderLineVector.size()));
		tRenderLine* wRenderLine = RenderLine(sRenderLine);
		assert((sRenderRun >= 0) && (sRenderRun < wRenderLine->Size()));
		return(&wRenderLine->m_RenderRunVector[sRenderRun]);
	}

	void tRenderParagraph::PosX(SkScalar sPosX) { m_PosX = sPosX; }
	void tRenderParagraph::PosY(SkScalar sPosY) { m_PosY = sPosY; }
	
	SkScalar tRenderParagraph::PosX() { return(m_PosX); }
	SkScalar tRenderParagraph::PosY() { return(m_PosY); }

	SkScalar tRenderParagraph::Diff(tRenderCursorWord sRenderCursor) {
		SkScalar wDiff = 0;
		if (sRenderCursor.m_RenderLine > 0) {
			// Lines above the view. A cut can leave the cursor past the last line.
			const tCursorIndex wCount = tCursorIndex(m_RenderLineVector.size());
			for (tCursorIndex wIndex = 0; (wIndex < sRenderCursor.m_RenderLine) && (wIndex < wCount); wIndex++) {
				tRenderLine* wLine = m_RenderLineVector[wIndex];
				if (wLine != nullptr) {
					wDiff -= wLine->Height();
				}
			}
		}
		return(wDiff);
	}

	SkRect tRenderParagraph::Rect() {
		return(m_Rect);
	}
	SkScalar tRenderParagraph::Height() {
		SkScalar wHeight=0;
		for (auto wRenderLine : m_RenderLineVector) {
			wHeight += wRenderLine->Height();
		}
		return(wHeight);
	}


	tRenderLine* tRenderParagraph::AddRenderLine(tRenderLine* sRenderLine) {
		m_RenderLineVector.push_back(sRenderLine);
		return((m_RenderLineVector[m_RenderLineVector.size() - 1]));
	}

	void tRenderParagraph::AlignLine(tRenderLine* sLine) {
		if ((sLine == nullptr) || (sLine->Size() == 0) || (m_Paragraph == nullptr)) return;
		tTextAlign wAlign = m_Paragraph->TextAlign();
		if ((wAlign != tTextAlign::center) && (wAlign != tTextAlign::right)) return;
		tRenderRun* wLast = sLine->LastRenderRun();
		if (wLast == nullptr) return;
		// Space left after the line, inside the view. Negative means the line already overflows.
		SkScalar wSlack = m_Rect.fRight - (wLast->m_PosX + wLast->m_TextWidth);
		if (wSlack <= 0) return;
		SkScalar wOffset = (wAlign == tTextAlign::center) ? wSlack * 0.5f : wSlack;
		for (auto& wRun : sLine->m_RenderRunVector) {
			wRun.m_PosX += wOffset;
		}
	}

	void tRenderParagraph::MakeRun(tRenderWordProcess* sRenderWordProcess, SkPaint* sPaint, SkPoint& sCurrentPoint, SkScalar sZoom) {
		if (m_Paragraph == nullptr) {
			return;
		}
		Clear();
		// Add New RenderLine
		tCursorWord wCursorWork(sRenderWordProcess->WordProcess(), m_Paragraph->NumParagraph(), 0, 0);
		tRenderLine* wRenderLine = AddRenderLine(new tRenderLine(this, sCurrentPoint.fY));
		// Loop on Run ===================================================
		do {
			// An emptied paragraph (a cut of every run) has no run to measure.
			if (wCursorWork.Run() == nullptr) {
				break;
			}
			tRenderRun  wRenderRun(wCursorWork.Run(), wRenderLine, sCurrentPoint.fX);

			// Calculate FontMetrics
			wRenderRun.TextAdvances(sPaint, sZoom);
			// A tab reaches the next tab stop. No effect on the other runs.
			wRenderRun.TabAdvance(wRenderRun.m_PosX - m_Rect.fLeft);
			// return line ?
			if (sRenderWordProcess->Wrap() && (wRenderRun.m_PosX + wRenderRun.m_TextWidth > m_Rect.fRight)) {
				// Place then Render Run to the left
				wRenderRun.m_PosX = m_Rect.fLeft;
				// At the start of the new line the tab stop changes.
				wRenderRun.TabAdvance(0);
				// Every run of the finished line takes the line height.
				for (auto& wLineRun : wRenderLine->m_RenderRunVector) {
					wLineRun.TextHeight(wRenderLine->Height());
				}
				// Change lines, reset Top Position
				sCurrentPoint.fX = m_Rect.fLeft;
				sCurrentPoint.fY += wRenderLine->Height();
#ifdef _DEBUG
				tRun* wRun = wCursorWork.Run();
				t16String wString = wRun->String();
				assert(wString != u"");
#endif
				// if RenderLine Not empty create 
				if (wRenderLine->m_RenderRunVector.size() != 0) {
					AlignLine(wRenderLine);
					// Add New RenderLine
					wRenderLine = AddRenderLine(new tRenderLine(this, sCurrentPoint.fY));
				}
			}
			wRenderRun.m_RenderLine = wRenderLine;
			tRenderRun* wRenderRunPt = wRenderLine->AddRenderRun(wRenderRun);
			// Prepare Next RenderRun
			sCurrentPoint.fX += wRenderRunPt->m_TextWidth;
			// Is bigger font and RendeLine ?
			// Place Fontmetric and Height in RenderLine
			if (wRenderRunPt->m_TextHeight > wRenderLine->Height()) {
				wRenderLine->Height(wRenderRunPt->m_TextHeight);
				wRenderLine->FontMetrics(wRenderRunPt->FontMetrics());
			}

		} while ((wCursorWork.RunNext()));

		// Every run of the last line takes the line height.
		for (auto& wLineRun : wRenderLine->m_RenderRunVector) {
			wLineRun.TextHeight(wRenderLine->Height());
		}
		AlignLine(wRenderLine);

		// Paragraph Change lines
		sCurrentPoint.fX = m_Rect.fLeft;
		sCurrentPoint.fY += wRenderLine->Height();
	}

	void tRenderParagraph::MakeLine(tRenderWordProcess* sRenderWordProcess) {
		SkPoint wCurrentPoint;
		// Relative to Rect of client 
		m_Rect=sRenderWordProcess->Rect();

		// Paragraph Y always 0 (see relative Pos)
		wCurrentPoint.fY = m_Rect.fTop;
		wCurrentPoint.fX = m_Rect.fLeft;
		MakeRun(sRenderWordProcess, nullptr, wCurrentPoint, sRenderWordProcess->Parent()->Zoom());
		// Get Size of render Paragraph
		m_Rect.fBottom = wCurrentPoint.fY;
	}

	void tRenderParagraph::Draw(tRenderCursorWord sRenderCursor,SkCanvas* sCanvas, SkPaint* sPaint, SkScalar sZoom) {
		for (auto wRenderLine : m_RenderLineVector) {
			wRenderLine->Draw(sCanvas, sPaint, sZoom);
		}
	}

	tBool  tRenderParagraph::SetRenderCursorByPosition(SkScalar sX, SkScalar  sY, tRenderCursorWord& sRenderCursor) {
		tCursorIndex wIndex = 0;
		for (auto wRenderLine : m_RenderLineVector) {
#ifdef _DEBUG
			SkScalar wMin = wRenderLine->RelativePosY();
			SkScalar wMax = wRenderLine->RelativePosY() + wRenderLine->Height();
			if ((sY >= wRenderLine->RelativePosY()) && (sY <= wRenderLine->RelativePosY() + wRenderLine->Height())) {
#else
			if ((sY >= wRenderLine->RelativePosY()) && (sY <= wRenderLine->RelativePosY() + wRenderLine->Height())) {
#endif // _DEBUG

				if (wRenderLine->SetRenderCursorByPosition(sX, sRenderCursor)) {
					sRenderCursor.m_RenderLine = wIndex;
					return(true);
				}
			}
			wIndex++;
		}
		return(false);
	}

	tBool  tRenderParagraph::SetRenderCursorByCursor(tCursorWord sCursor, tRenderCursorWord& sRenderCursor) {
		tCursorIndex wIndex = 0;
		for (auto wRenderLine : m_RenderLineVector) {
			if (wRenderLine->SetRenderCursorByCursor(sCursor, sRenderCursor)) {
				sRenderCursor.m_RenderLine = wIndex;
				return(true);
			}
			wIndex++;
		}
		return(false);
	}
#ifdef checkword
	void tRenderParagraph::Check() {
		for (auto wRenderLine : m_RenderLineVector) {
			wRenderLine->Check();
		}
	}
#endif

	// SkRenderCursorWord =====================================================
	tRenderCursorWord::tRenderCursorWord(tRenderWordProcess* sRenderWordProcess) : tClass(),
		m_RenderWordProcess(sRenderWordProcess),
		m_Paragraph(0),
		m_RenderLine(0),
		m_RenderRun(0),
		m_Char(0) {
	};

	tCursorWord tRenderCursorWord::CursorWord() {
		tCursorWord wCursor(m_RenderWordProcess->WordProcess(), m_Paragraph, RunIndex(), m_Char);
		return(wCursor);
	}

	void tRenderCursorWord::CursorWord(tCursorWord sCursor) {
		if (m_RenderWordProcess->SetRenderCursorByCursor(sCursor, *this)) {
			return;
		}
		// The paragraph was removed, as by a cut. Stay on the first line.
		tWordProcess* wWord = m_RenderWordProcess->WordProcess();
		tCursorWord wStart(wWord, 0, 0, 0);
		if ((wWord == nullptr) || !m_RenderWordProcess->SetRenderCursorByCursor(wStart, *this)) {
			GotoTop();
		}
	}


	tRenderParagraph* tRenderCursorWord::RenderParagraph() {
		// Link with WordProcess
		return(m_RenderWordProcess->RenderParagraph(tCursorWord(m_RenderWordProcess->WordProcess(), 
			m_Paragraph, 
			0, 
			0).Paragraph()));
	}

	tRenderLine* tRenderCursorWord::RenderLine() {
		tRenderParagraph* wParagraph = RenderParagraph();
		if (wParagraph == nullptr) return(nullptr);
		return(wParagraph->RenderLine(m_RenderLine));
	}

	tRenderRun* tRenderCursorWord::RenderRun() {
		tRenderParagraph* wParagraph = RenderParagraph();
#ifdef checkword
		assert(wParagraph != nullptr);
#endif // checkword
		return(wParagraph->RenderRun(m_RenderLine, m_RenderRun));
	}

	tCursorIndex tRenderCursorWord::RunIndex() {
		tRenderParagraph* wRenderParagraph = RenderParagraph();
		if (wRenderParagraph == nullptr) return(0);
		tParagraph* wParagraph = wRenderParagraph->m_Paragraph;
		tRenderRun* wRenderRun = RenderRun();
#ifdef checkword
		assert(wRenderRun != nullptr);
#endif // checkword

		// Link with WordProcess
		return(wParagraph->RunIndex(wRenderRun->m_Run));
	}

	void tRenderCursorWord::Char(tCursorIndex sChar) { m_Char = sChar; }
	tCursorIndex tRenderCursorWord::Char() {
		return(m_Char);
	}

	void tRenderCursorWord::ScrollTop(tRenderCursorWord sRenderCursorWord) {
#ifdef debugword
		cout << "Cursor Top Paragraph :" << m_Paragraph << " Render Line:" << m_RenderLine << endl;
#endif
		m_RenderWordProcess->m_RenderCursorTop = sRenderCursorWord;
		m_RenderWordProcess->MakeParagraphRender(m_RenderWordProcess->m_RenderCursorTop, m_RenderWordProcess->m_RenderCursorBottom, nullptr);
		m_RenderWordProcess->m_Parent->InvalidateSelf();
	};

	void tRenderCursorWord::ResetBottomToTop() {
		tParagraph* wParagraph = m_RenderWordProcess->WordProcess()->Paragraph(m_Paragraph);
		// The line was in a paragraph the cut removed.
		if (wParagraph == nullptr) {
			GotoTop();
			ScrollTop(*this);
			return;
		}
		tRenderParagraph* wRenderParagraph = m_RenderWordProcess->RenderParagraph(wParagraph);
		tRenderCursorWord wCursor(*this);
		if (wRenderParagraph == nullptr) {
			wRenderParagraph = m_RenderWordProcess->AddRenderParagraph(wParagraph);
			// Just for size of line
			wRenderParagraph->MakeLine(m_RenderWordProcess);
		}
		if ((wRenderParagraph == nullptr) || (wRenderParagraph->Size() == 0)) {
			GotoTop();
			ScrollTop(*this);
			return;
		}

		SkRect wRect = m_RenderWordProcess->Rect();

		// Reset Cursor to first Line =================================
		wCursor.m_Paragraph = m_Paragraph;
		wCursor.m_RenderLine = m_RenderLine;
		if (wCursor.m_RenderLine >= tCursorIndex(wRenderParagraph->Size())) {
			wCursor.m_RenderLine = tCursorIndex(wRenderParagraph->Size()) - 1;
		}
		if (wCursor.m_RenderLine < 0) {
			wCursor.m_RenderLine = 0;
		}
		wCursor.m_RenderRun = 0;
		wCursor.m_Char = 0;
		tRenderCursorWord wLastGoodTop = wCursor;
		SkScalar wHeight = wRenderParagraph->RenderLine(0)->Height() + 12 * m_RenderWordProcess->Parent()->Zoom();

		SkScalar wPosY = wRect.height() - wHeight;
		wPosY -= wRenderParagraph->m_RenderLineVector[wCursor.m_RenderLine]->Height();

		// Search Top: walk the lines upward, paragraph 0 included, while
		// they still fit above the cursor line.
		while (wPosY > 0) {
            tInt wIndex = tInt(wCursor.m_RenderLine);
			// Loop of each line ==============================================
			do {
				wPosY -= wRenderParagraph->RenderLine(wIndex)->Height();
				if (wPosY <= 0) {
					break;
				}
				wCursor.m_RenderLine = wIndex;
				wLastGoodTop = wCursor;
				wIndex--;
			} while(wIndex>=0);

			if ((wPosY <= 0) || (wCursor.m_Paragraph == 0)) break;

			wCursor.m_Paragraph--;
			wRenderParagraph = wCursor.RenderParagraph();
			if (wRenderParagraph == nullptr) {
				tParagraph* wAbove = m_RenderWordProcess->m_WordProcess->Paragraph(wCursor.m_Paragraph);
				if (wAbove == nullptr) {
					break;
				}
				wRenderParagraph = m_RenderWordProcess->AddRenderParagraph(wAbove);
				// Just for size of line
				wRenderParagraph->MakeLine(m_RenderWordProcess);
			}
			if ((wRenderParagraph == nullptr) || (wRenderParagraph->Size() == 0)) {
				break;
			}
			wCursor.m_RenderLine = tInt(wRenderParagraph->Size())-1;

		}
		ScrollTop(wLastGoodTop);
	}
	void tRenderCursorWord::ResetTop() {
		tRenderCursorWord wCursorTop(*this);

		// Reset Cursor to Last Line
		wCursorTop.m_RenderLine = m_RenderLine;
		wCursorTop.m_RenderRun = 0;
		wCursorTop.m_Char = 0;

		ScrollTop(wCursorTop);
	}


	void tRenderCursorWord::GotoTop() {
		m_Paragraph = 0;
		m_RenderLine = 0;
		m_RenderRun = 0;
		m_Char = 0;
	}

	void tRenderCursorWord::GotoEnd() {
		// Get Last Paragraph
		m_Paragraph = tInt(m_RenderWordProcess->WordProcess()->ParagraphCount()) - 1;
		tParagraph* wParagraph = m_RenderWordProcess->WordProcess()->Paragraph(m_Paragraph);
		tRenderParagraph* wRenderParagraph = RenderParagraph();
		
		if (wRenderParagraph == nullptr) {
			wRenderParagraph = m_RenderWordProcess->AddRenderParagraph(wParagraph);
			wRenderParagraph->MakeLine(m_RenderWordProcess);
		}

		m_RenderLine = tInt(wRenderParagraph->Size()) - 1;
		tRenderLine* wRenderLine = wRenderParagraph->m_RenderLineVector[m_RenderLine];
		m_RenderRun = tInt(wRenderLine->Size()) - 1;
		m_Char = tInt(wRenderLine->LastRenderRun()->Size()) - 1;
	};

	tBool  tRenderCursorWord::ParagraphNext() {
		tCursorWord wCursor(m_RenderWordProcess->WordProcess(), m_Paragraph, 0, 0);
		if (wCursor.ParagraphNext()) {
			m_Paragraph++; // Next Render paragraph
			m_RenderLine = 0;
			if (m_RenderWordProcess->IsBelowView(*this)) {
				ResetBottomToTop();
			}
			// Get RenderLine
			tBool wFound = m_RenderWordProcess->SetRenderCursorByCursor(wCursor, *this);
#ifdef debugword
			if (!wFound) {
				cout << "Error " << "SetRenderCursorByCursor(" << m_Paragraph << ")" << endl;
				cout << "--> Top (p:" << m_RenderWordProcess->m_RenderCursorTop.m_Paragraph;
				cout << ",l:" << m_RenderWordProcess->m_RenderCursorTop.m_RenderLine << ") ";
				cout << " Bottom(p:" << m_RenderWordProcess->m_RenderCursorBottom.m_Paragraph;
				cout << ",l:" << m_RenderWordProcess->m_RenderCursorBottom.m_RenderLine << ") " << endl;
			} else {
				cout << "SetRenderCursorByCursor(" << m_Paragraph << "," << m_RenderLine  << ")" << endl;
			}
#else
			(void)wFound;
#endif
			return(true);
		};
		return(false);
	}

	tBool  tRenderCursorWord::ParagraphPrec() {
		tCursorWord wCursor(m_RenderWordProcess->WordProcess(), m_Paragraph, 0, 0);
		if (wCursor.ParagraphPrec()) {
			m_Paragraph--;
			tRenderParagraph* wRenderParagraph = RenderParagraph();
			
			if (wRenderParagraph == nullptr) {
				wRenderParagraph = m_RenderWordProcess->AddRenderParagraph(wCursor.Paragraph());
				wRenderParagraph->MakeLine(m_RenderWordProcess);
			}
			m_RenderLine = tInt(wRenderParagraph->Size()) - 1;
			if (CompareLine(m_RenderWordProcess->m_RenderCursorTop) < 0) {
				tRenderCursorWord wCursorTop(*this);

				// Reset Cursor to Last Line
				wCursorTop.m_RenderLine = m_RenderLine;
				wCursorTop.m_RenderRun = 0;
				wCursorTop.m_Char = 0;

				ScrollTop(wCursorTop);
			}
			m_RenderWordProcess->SetRenderCursorByCursor(wCursor, *this);
			return(true);
		};
		return(false);
	}

	tBool  tRenderCursorWord::LineNext() {
		if (m_RenderLine < RenderParagraph()->Size() - 1) {
			m_RenderLine++;
			m_RenderRun = 0;
			m_Char = 0;
			if (m_RenderWordProcess->IsBelowView(*this)) {
				ResetBottomToTop();
			}

			return(true);
		}
		else {
			return(ParagraphNext());
		}
		return(false);
	}

	tBool tRenderCursorWord::StepLine(tBool sDown) {
		if (sDown) {
			tRenderParagraph* wParagraph = RenderParagraph();
			if (wParagraph == nullptr) return(false);
			if (m_RenderLine < tInt(wParagraph->Size()) - 1) {
				m_RenderLine++;
				m_RenderRun = 0;
				m_Char = 0;
				return(true);
			}
			tCursorWord wCursor(m_RenderWordProcess->WordProcess(), m_Paragraph, 0, 0);
			if (!wCursor.ParagraphNext()) return(false);
			m_Paragraph++;
			m_RenderLine = 0;
			m_RenderRun = 0;
			m_Char = 0;
			if (RenderParagraph() == nullptr) {
				tParagraph* wModel = m_RenderWordProcess->WordProcess()->Paragraph(m_Paragraph);
				tRenderParagraph* wRender = m_RenderWordProcess->AddRenderParagraph(wModel);
				wRender->MakeLine(m_RenderWordProcess);
			}
			return(true);
		}
		if (m_RenderLine > 0) {
			m_RenderLine--;
			m_RenderRun = 0;
			m_Char = 0;
			return(true);
		}
		tCursorWord wCursor(m_RenderWordProcess->WordProcess(), m_Paragraph, 0, 0);
		if (!wCursor.ParagraphPrec()) return(false);
		m_Paragraph--;
		tRenderParagraph* wRender = RenderParagraph();
		if (wRender == nullptr) {
			wRender = m_RenderWordProcess->AddRenderParagraph(wCursor.Paragraph());
			wRender->MakeLine(m_RenderWordProcess);
		}
		m_RenderLine = tInt(wRender->Size()) - 1;
		m_RenderRun = 0;
		m_Char = 0;
		return(true);
	}

	tBool tRenderCursorWord::PageMove(tBool sDown) {
		SkScalar wPage = m_RenderWordProcess->Rect().height();
		if (wPage < 1) wPage = 1;
		auto wAdvance = [&](tRenderCursorWord& sCursor) -> tBool {
			SkScalar wWalked = 0;
			tBool wMoved = false;
			while (wWalked < wPage) {
				tRenderLine* wLine = sCursor.RenderLine();
				SkScalar wHeight = (wLine != nullptr) ? wLine->Height() : 0;
				if (wHeight < 1) wHeight = 1;
				// Keep the last line that still fits, but always move at least one.
				if (wMoved && (wWalked + wHeight > wPage)) break;
				if (!sCursor.StepLine(sDown)) break;
				wMoved = true;
				wWalked += wHeight;
			}
			return(wMoved);
		};
		tRenderCursorWord wTop = m_RenderWordProcess->m_RenderCursorTop;
		tBool wTopMoved = wAdvance(wTop);
		tBool wCaretMoved = wAdvance(*this);
		if (!wTopMoved && !wCaretMoved) return(false);
		if (wTopMoved) ScrollTop(wTop);
		if (CompareLine(m_RenderWordProcess->m_RenderCursorTop) < 0) {
			ResetTop();
		}
		if (m_RenderWordProcess->IsBelowView(*this)) {
			ResetBottomToTop();
		}
		return(true);
	}

	tBool tRenderCursorWord::PageNext() { return(PageMove(true)); }
	tBool tRenderCursorWord::PagePrec() { return(PageMove(false)); }

	tBool  tRenderCursorWord::LinePrec(tBool  sEnd) {
		if (m_RenderLine > 0) {
			m_RenderLine--;
			if (sEnd) {
				tRenderLine* wRenderLine = RenderParagraph()->m_RenderLineVector[m_RenderLine];
				m_RenderRun = tInt(wRenderLine->m_RenderRunVector.size()) - 1;
				m_Char = tInt(wRenderLine->LastRenderRun()->Size()) - 1;
			}
			else {
				m_RenderRun = 0;
				m_Char = 0;
			}
			if (CompareLine(m_RenderWordProcess->m_RenderCursorTop) < 0) {
				ScrollTop(*this);
			}
			return(true);
		}
		else {
			tBool  wOk = ParagraphPrec();
			if (!sEnd) {
				m_RenderRun = 0;
				m_Char = 0;
			}
			return(wOk);
		}
		return(false);
	}

	tBool  tRenderCursorWord::RunNext() {
		tRenderLine* wRenderLine = RenderLine();
		if (m_RenderRun < wRenderLine->Size() - 1) {
			m_RenderRun++;
			m_Char = 0;
			return(true);
		}
		return(false);
	}

	tBool  tRenderCursorWord::RunPrec() {
		if (m_RenderRun > 0) {
			m_RenderRun--;
			m_Char = tInt(RenderRun()->Size()) - 1;
			return(true);
		}
		return(false);
	}

	tBool  tRenderCursorWord::Next() {
		tRenderRun* wRenderRun = RenderRun();
		if (m_Char < wRenderRun->Size() - 1) {
			m_Char++;
			return(true);
		}
		return(false);
	}

	tBool  tRenderCursorWord::Prec() {
		if (m_Char > 0) {
			m_Char--;
			return(true);
		}
		return(false);
	}

	tBool  tRenderCursorWord::RunRight() {
		if (!RunNext()) {
			return(LineNext());
		}
		return(true);
	}

	tBool  tRenderCursorWord::RunLeft() {
		if (!RunPrec()) {
			return(LinePrec());
		}
		return(true);
	}

	tBool  tRenderCursorWord::CharRight() {
		if (!Next()) {
			if (!RunNext()) {
				return(LineNext());
			}
		}
		return(true);
	}

	tBool  tRenderCursorWord::CharLeft() {
		if (!Prec()) {
			if (!RunPrec()) {
				return(LinePrec());
			}
		}
		return(true);
	}

	// A word is one Word run. Spaces, tabs and line breaks sit between them.
	static tBool IsWordRun(tRenderCursorWord& sCursor) {
		tRenderRun* wRender = sCursor.RenderRun();
		if ((wRender == nullptr) || (wRender->Run() == nullptr)) return(false);
		return(wRender->Run()->TypeRun() == tTypeRun::Word);
	}

	tBool tRenderCursorWord::WordRight() {
		tCursorIndex wParagraph = m_Paragraph;
		tCursorIndex wLine = m_RenderLine;
		tCursorIndex wRun = m_RenderRun;
		tCursorIndex wChar = m_Char;
		// Leave the word the caret is in, even from its first character.
		if (IsWordRun(*this)) {
			if (!RunRight()) return(false);
		}
		for (tInt wGuard = 0; wGuard < 10000; ++wGuard) {
			if (IsWordRun(*this)) {
				m_Char = 0;
				return(true);
			}
			tRenderRun* wRender = RenderRun();
			tRun* wRunPtr = (wRender != nullptr) ? wRender->Run() : nullptr;
			if ((wRunPtr != nullptr) && (wRunPtr->TypeRun() == tTypeRun::EndOfText)) break;
			if (!RunRight()) break;
		}
		tBool wMoved = (m_Paragraph != wParagraph) || (m_RenderLine != wLine) || (m_RenderRun != wRun) || (m_Char != wChar);
		return(wMoved);
	}

	tBool tRenderCursorWord::WordLeft() {
		// Mid-word: the previous boundary is the start of this word.
		if (IsWordRun(*this) && (m_Char > 0)) {
			m_Char = 0;
			return(true);
		}
		if (!RunLeft()) return(false);
		for (tInt wGuard = 0; wGuard < 10000; ++wGuard) {
			if (IsWordRun(*this)) {
				m_Char = 0;
				return(true);
			}
			if (!RunLeft()) break;
		}
		return(true);
	}

	void tRenderCursorWord::PlaceAtVisualX(SkScalar sX) {
		tRenderLine* wLine = RenderLine();
		if ((wLine == nullptr) || wLine->m_RenderRunVector.empty()) {
			return;
		}
		tInt wBestRun = 0;
		tInt wBestChar = 0;
		SkScalar wBestDist = 0;
		tBool wHave = false;
		tInt wRunIndex = 0;
		for (auto& wRun : wLine->m_RenderRunVector) {
			SkScalar wX = wRun.RelativePosX();
			tInt wCount = tInt(wRun.Size());
			for (tInt wChar = 0; wChar < wCount; wChar++) {
				SkScalar wDist = wX - sX;
				if (wDist < 0) wDist = -wDist;
				if (!wHave || (wDist < wBestDist)) {
					wHave = true;
					wBestDist = wDist;
					wBestRun = wRunIndex;
					wBestChar = wChar;
				}
				wX += wRun.CharSize(wChar);
			}
			wRunIndex++;
		}
		if (wHave) {
			m_RenderRun = wBestRun;
			m_Char = wBestChar;
		}
	}

	SkRect tRenderCursorWord::Caret() {
		SkRect wRect{ 0,0,0,0 };
		tRenderLine* wRenderLine = RenderLine();
		if (wRenderLine == nullptr) { return(wRect); }
		tRenderRun* wRenderRun = RenderRun();
		if (wRenderRun == nullptr) { return(wRect); }

		SkScalar wLeft = wRenderRun->RelativePosX();
		SkScalar wTop = wRenderRun->RelativePosY();
#ifdef _DEBUG
		tRun* wRun = wRenderRun->Run();
		t16String wString = wRun->String();
		assert(wString != u"");
#endif
		for (tInt wChar = 0; wChar < m_Char; wChar++) wLeft += wRenderRun->CharSize(wChar);

		// Line top is the glyph top. Height is the line box (ascent, descent, leading).
		SkScalar wHeight = wRenderLine->Height();
		if (wHeight <= 0) {
			SkFontMetrics wFontMetrics = wRenderLine->FontMetrics();
			wHeight = -wFontMetrics.fAscent + wFontMetrics.fDescent;
		}
		if (wHeight < 0) wHeight = 0;

		// Thin bar, at least 3 layout pixels, and at least one pixel per zoom step.
		SkScalar wBar = 3;
		if (m_RenderWordProcess != nullptr && m_RenderWordProcess->Parent() != nullptr) {
			SkScalar wZoom = m_RenderWordProcess->Parent()->Zoom();
			if (wZoom > wBar) wBar = wZoom;
		}

		wRect.fLeft = wLeft;
		wRect.fTop = wTop;
		wRect.fRight = wLeft + wBar;
		wRect.fBottom = wTop + wHeight;
		return(wRect);
	}

	SkRect tRenderCursorWord::CaretSelect(tBool  sRight) {
		SkRect wRect{ 0,0,0,0 };
		// Get Line FontMetrics
		tRenderLine* wRenderLine = RenderLine();
		if (wRenderLine == nullptr) { return(wRect); }

		tRenderRun* wRenderRun = RenderRun();
		if (wRenderRun == nullptr) { return(wRect); }
		SkScalar wLeft = wRenderRun->RelativePosX();
		SkScalar wTop = wRenderRun->RelativePosY();
#ifdef _DEBUG
		tRun* wRun = wRenderRun->Run();
		t16String wString = wRun->String();
		assert(wString != u"");
#endif

		wRect.fTop = wTop; 
		wRect.fBottom = wTop + wRenderLine->Height();
		if (sRight) {
			wRect.fLeft = wLeft;
			wRect.fRight = wLeft + wRenderRun->TextWidthPos(m_Char);
		}
		else {
			wRect.fLeft = wLeft + wRenderRun->TextWidthPos(m_Char);
			wRect.fRight = wLeft + wRenderRun->TextWidth();
		}
		return(wRect);
	}

#ifdef debugword
	void tRenderCursorWord::Debug() {
		cout << "Render Cursor {" << m_Paragraph << "," << m_RenderLine << "," << m_RenderRun << "," << m_Char << "}";
	}
#endif

	// Lexicographic order: paragraph, line, run, char. Negative, zero or positive.
	tInt tRenderCursorWord::Compare(const tRenderCursorWord& sCursor) const {
		if (m_Paragraph != sCursor.m_Paragraph) return(m_Paragraph < sCursor.m_Paragraph ? -1 : 1);
		if (m_RenderLine != sCursor.m_RenderLine) return(m_RenderLine < sCursor.m_RenderLine ? -1 : 1);
		if (m_RenderRun != sCursor.m_RenderRun) return(m_RenderRun < sCursor.m_RenderRun ? -1 : 1);
		if (m_Char != sCursor.m_Char) return(m_Char < sCursor.m_Char ? -1 : 1);
		return(0);
	}

	// Line order only: paragraph then line. Top and Bottom mark lines, their run
	// and char are always 0, so a full comparison would misplace any cursor on
	// those lines (hidden caret, spurious scroll).
	tInt tRenderCursorWord::CompareLine(const tRenderCursorWord& sCursor) const {
		if (m_Paragraph != sCursor.m_Paragraph) return(m_Paragraph < sCursor.m_Paragraph ? -1 : 1);
		if (m_RenderLine != sCursor.m_RenderLine) return(m_RenderLine < sCursor.m_RenderLine ? -1 : 1);
		return(0);
	}

	tBool tRenderCursorWord::operator < (const tRenderCursorWord& sCursor) { return(Compare(sCursor) < 0); }
	tBool tRenderCursorWord::operator > (const tRenderCursorWord& sCursor) { return(Compare(sCursor) > 0); }
	tBool tRenderCursorWord::operator <= (const tRenderCursorWord& sCursor) { return(Compare(sCursor) <= 0); }
	tBool tRenderCursorWord::operator >= (const tRenderCursorWord& sCursor) { return(Compare(sCursor) >= 0); }
	tBool tRenderCursorWord::operator == (const tRenderCursorWord& sCursor) { return(Compare(sCursor) == 0); }
	tBool tRenderCursorWord::operator != (const tRenderCursorWord& sCursor) { return(Compare(sCursor) != 0); }

	tBool tRenderCursorWord::operator < (const tCursorWord& sCursor) { return(CursorWord() < sCursor); }
	tBool tRenderCursorWord::operator > (const tCursorWord& sCursor) { return(CursorWord() > sCursor); }
	tBool tRenderCursorWord::operator <= (const tCursorWord& sCursor) { return(CursorWord() <= sCursor); }
	tBool tRenderCursorWord::operator >= (const tCursorWord& sCursor) { return(CursorWord() >= sCursor); }
	tBool tRenderCursorWord::operator == (const tCursorWord& sCursor) { return(CursorWord() == sCursor); }
	tBool tRenderCursorWord::operator != (const tCursorWord& sCursor) { return(!(*this == sCursor)); }


	// CallBack with WordProcess for Rendering ================================

	tRenderWordProcessCallback::tRenderWordProcessCallback(tRenderWordProcess* sRenderWordProcess) :
		tWordProcessCallBack(),
		m_RenderWordProcess(sRenderWordProcess) {}


	void tRenderWordProcessCallback::FreeAllParagraphRender() {
		m_RenderWordProcess->ClearParagrahRender(); 
		m_RenderWordProcess->InvalidateText();
	}

	void tRenderWordProcessCallback::FreeParagraphRender(tParagraph* sParagraph) {
		m_RenderWordProcess->DeleteRenderParagraph(sParagraph);
	}
	
	void tRenderWordProcessCallback::CursorTop(tCursorWord sCursor) {
		m_RenderWordProcess->CursorTop(sCursor);
	}
	
	void tRenderWordProcessCallback::Cursor(tCursorWord sCursor) {
		m_RenderWordProcess->Cursor(sCursor);
	}

#ifdef checkword
	void tRenderWordProcessCallback::Check() {
		m_RenderWordProcess->Check();
	}
#endif

	// SkRenderWordProcess ====================================================
	tRenderWordProcess::tRenderWordProcess(tWordProcess* sWordProcess, tWidget* sParent) : tClass(),
		m_WordProcess(sWordProcess),
		m_Parent(sParent),
		m_Rect{},
		m_RenderCursorTop(this),
		m_RenderCursorBottom(this),
		m_BottomClipped(false),
		m_AllowReturn(false),
		m_AllowTab(false),
		m_Wrap(false),
		m_ScrollX(0),
		m_WheelCarry(0),
		m_RenderCursor(this),
		m_RenderCursorSelect(this),
		m_Click(false),
		m_DragX(0),
		m_DragY(0),
		m_CaretGoal(false),
		m_CaretGoalX(0),
		m_Shift(false),
		m_Ctrl(false),
#ifdef __APPLE__
        m_Command(false),
#endif
		m_Api(nullptr) {
			m_WordProcess->WordProcessCallBack(new tRenderWordProcessCallback(this));
	}

	void tRenderWordProcess::Api(tkWordApi* sApi) { m_Api = sApi; }
	
	tRenderWordProcess::~tRenderWordProcess() {
		Clear();
		m_RenderCursorTop.GotoTop();
		m_RenderCursorBottom.GotoTop();
		m_RenderCursor.GotoTop();
	}

	void tRenderWordProcess::Clear() {
		ClearParagrahRender();
	}
	void tRenderWordProcess::ClearParagrahRender() {
		for (auto wParagraph : m_RenderParagraphMap) delete(wParagraph.second);
		m_RenderParagraphMap.clear();
	}


	tWordProcess* tRenderWordProcess::WordProcess() { return(m_WordProcess); }

	void tRenderWordProcess::AllowReturn(tBool sAllow) { m_AllowReturn = sAllow; }
	tBool tRenderWordProcess::AllowReturn() { return(m_AllowReturn); }

	void tRenderWordProcess::AllowTab(tBool sAllow) { m_AllowTab = sAllow; }
	tBool tRenderWordProcess::AllowTab() { return(m_AllowTab); }

	void tRenderWordProcess::Wrap(tBool sWrap) {
		if (m_Wrap == sWrap) {
			return;
		}
		m_Wrap = sWrap;
		m_ScrollX = 0;
		ClearParagrahRender();
		// Nothing to lay out yet when called before the text is set.
		if (m_WordProcess->ParagraphCount() > 0) {
			InvalidateTextCursor();
		}
	}
	tBool tRenderWordProcess::Wrap() { return(m_Wrap); }

	void tRenderWordProcess::EnsureHorizontalScroll(tRenderCursorWord sCursor) {
		SkScalar wPrevious = m_ScrollX;
		if (m_Wrap || (m_Rect.width() <= 0)) {
			m_ScrollX = 0;
		} else {
			SkRect wCaret = sCursor.Caret();
			// Unknown caret (line not rendered yet): keep the current scroll.
			if (wCaret == SkRect{ 0, 0, 0, 0 }) return;
			SkScalar wX = wCaret.fLeft;
			// The character under the caret (the end marker at the end of the
			// text) must stay whole in the view, not just the caret bar.
			SkScalar wRight = wCaret.fRight;
			tRenderRun* wRenderRun = sCursor.RenderRun();
			if (wRenderRun != nullptr) {
				SkScalar wCharRight = wX + wRenderRun->CharSize(tSize(sCursor.m_Char));
				if (wCharRight > wRight) wRight = wCharRight;
			}
			SkScalar wPad = 4;
			SkScalar wVisibleLeft = m_Rect.fLeft + m_ScrollX;
			SkScalar wVisibleRight = m_Rect.fRight + m_ScrollX;
			if (wX < wVisibleLeft + wPad) {
				m_ScrollX = wX - m_Rect.fLeft - wPad;
			} else if (wRight > wVisibleRight - wPad) {
				m_ScrollX = wRight - m_Rect.fRight + wPad;
			}
			if (m_ScrollX < 0) {
				m_ScrollX = 0;
			}
		}
		// The text moved under the view: repaint.
		if ((m_ScrollX != wPrevious) && (m_Parent != nullptr)) {
			m_Parent->InvalidateSelf();
		}
	}

	SkRect tRenderWordProcess::Rect() { return(m_Rect); }
		
	tWidget* tRenderWordProcess::Parent() { return(m_Parent); }


	void tRenderWordProcess::Cursor(tCursorWord sCursor) { m_WordProcess->Cursor(sCursor); }
	tCursorWord tRenderWordProcess::Cursor() { return(m_WordProcess->Cursor()); }

	void tRenderWordProcess::CursorTop(tCursorWord sCursor) {
		// A placed editor can take a key before any line exists. Build the
		// document, then anchor the view. A missing line must not abort.
		if (m_WordProcess != nullptr) {
			m_WordProcess->EnsureDocument();
		}
		if (SetRenderCursorLineByCursor(sCursor, m_RenderCursorTop)) {
			return;
		}
		if (m_WordProcess == nullptr) {
			return;
		}
		tCursorWord wStart(m_WordProcess, 0, 0, 0);
		SetRenderCursorLineByCursor(wStart, m_RenderCursorTop);
	}
	tCursorWord tRenderWordProcess::CursorTop() { return(m_RenderCursorTop.CursorWord()); }

	void tRenderWordProcess::RenderCursorTop(tRenderCursorWord sRenderCursor) { m_RenderCursorTop = sRenderCursor; }
	tRenderCursorWord tRenderWordProcess::RenderCursorTop() { return(m_RenderCursorTop); }
	
	tRenderParagraph* tRenderWordProcess::RenderParagraph(tParagraph* sParagraph) {
		tRenderParagraphMap::iterator wIterator;
		wIterator = m_RenderParagraphMap.find(sParagraph);
		if (wIterator != m_RenderParagraphMap.end()) {
			return((*wIterator).second);
		}
		return(nullptr);
	}

	tRenderParagraph* tRenderWordProcess::AddRenderParagraph(tParagraph* sParagraph) {
		tRenderParagraphMap::iterator wIterator;
		wIterator = m_RenderParagraphMap.find(sParagraph);
		if (wIterator == m_RenderParagraphMap.end()) {
			tRenderParagraph* wRenderParagraph = new tRenderParagraph(sParagraph);
			m_RenderParagraphMap[sParagraph]= wRenderParagraph;
			return(wRenderParagraph);
		}
		return((*wIterator).second);
	}

	tBool  tRenderWordProcess::DeleteRenderParagraph(tParagraph* sParagraph) {
		tRenderParagraphMap::iterator wIterator;

		wIterator = m_RenderParagraphMap.find(sParagraph);
		if (wIterator != m_RenderParagraphMap.end()) {
			delete((*wIterator).second);
			m_RenderParagraphMap.erase(wIterator);
			return(true);
		}
		return(false);
	}

	void tRenderWordProcess::EnsureParagraphRender() {
		// A style change (focus color, font) drops the layout. Rebuild it so
		// that a position can be resolved before the next paint.
		if (!m_RenderParagraphMap.empty()) return;
		SkPaint wPaint;
		MakeParagraphRender(m_RenderCursorTop, m_RenderCursorBottom, &wPaint);
	}

	tBool  tRenderWordProcess::SetRenderCursorByPosition(SkScalar sX, SkScalar  sY, tRenderCursorWord& sRenderCursor) {
		EnsureParagraphRender();
		// First and last rendered paragraphs, for a click above or below the text.
		tRenderParagraph* wFirst = nullptr;
		tCursorIndex wFirstIndex = 0;
		SkScalar wFirstMin = 0;
		tRenderParagraph* wLast = nullptr;
		tCursorIndex wLastIndex = 0;
		for (auto wParagraphIndex = m_RenderCursorTop.m_Paragraph; wParagraphIndex <= m_RenderCursorBottom.m_Paragraph; wParagraphIndex++) {
			tParagraph* wParagraph = m_WordProcess->Paragraph(wParagraphIndex);
			if (wParagraph != nullptr) {
				tRenderParagraph* wRenderParagraph = RenderParagraph(wParagraph);
				if ((wRenderParagraph != nullptr) && (wRenderParagraph->Size() > 0)) {
					SkScalar wMin = wRenderParagraph->RenderLine(0)->RelativePosY();
					SkScalar wMax = wMin + wRenderParagraph->Height();
					if ((sY >= wMin) && (sY <= wMax)) {
						if (wRenderParagraph->SetRenderCursorByPosition(sX, sY, sRenderCursor)) {
							sRenderCursor.m_Paragraph = wParagraphIndex;
							return(true);
						}
					}
					if (wFirst == nullptr) {
						wFirst = wRenderParagraph;
						wFirstIndex = wParagraphIndex;
						wFirstMin = wMin;
					}
					wLast = wRenderParagraph;
					wLastIndex = wParagraphIndex;
				}
			}
		}
		// Outside every line: snap to the first line above, else to the last.
		tRenderParagraph* wSnap = wLast;
		tCursorIndex wSnapIndex = wLastIndex;
		tCursorIndex wLine = (wLast != nullptr) ? tCursorIndex(wLast->Size()) - 1 : 0;
		if ((wFirst != nullptr) && (sY < wFirstMin)) {
			wSnap = wFirst;
			wSnapIndex = wFirstIndex;
			wLine = 0;
		}
		if (wSnap == nullptr) return(false);
		if (!wSnap->RenderLine(wLine)->SetRenderCursorByPosition(sX, sRenderCursor)) return(false);
		sRenderCursor.m_RenderLine = wLine;
		sRenderCursor.m_Paragraph = wSnapIndex;
		return(true);
	}

	tBool tRenderWordProcess::SetRenderCursorByCursor(tCursorWord sCursor, tRenderCursorWord& sRenderCursor) {
		sRenderCursor.m_Paragraph = sCursor.m_Paragraph;
		tParagraph* wParagraph = m_WordProcess->Paragraph(sRenderCursor.m_Paragraph);
		// A missing paragraph must not be stored: MakeRun would call NumParagraph on null.
		if (wParagraph == nullptr) {
			return(false);
		}
		tRenderParagraph* wRenderParagraph = RenderParagraph(wParagraph);
		// If RenderParagraph null Create it 
		if (wRenderParagraph == nullptr) {
			// Create and Make Line
			wRenderParagraph = AddRenderParagraph(wParagraph);
			wRenderParagraph->MakeLine(this);
		}
		return(wRenderParagraph->SetRenderCursorByCursor(sCursor, sRenderCursor));
	}

	tBool tRenderWordProcess::SetRenderCursorLineByCursor(tCursorWord sCursor, tRenderCursorWord& sRenderCursor) {
		if (SetRenderCursorByCursor(sCursor, sRenderCursor)) {
			sRenderCursor.m_RenderRun = 0;
			sRenderCursor.m_Char = 0;
			return(true);
		}
		return(false);
	}


	SkRect tRenderWordProcess::GetRectCursor(tRenderCursorWord& sRenderCursor, tBool sRight) {
		SkRect wRect{ 0, 0, 0, 0 };
		// Top and Bottom are line markers: compare lines, not characters.
		tBool wAbove = sRenderCursor.CompareLine(m_RenderCursorTop) < 0;
		tBool wBelow = sRenderCursor.CompareLine(m_RenderCursorBottom) > 0;
		if (wAbove) {
			wRect.fRight = m_Rect.width();
			return(wRect);
		}
		if (wBelow) {
			wRect.fRight = m_Rect.width();
			wRect.fTop = m_Rect.height();
			wRect.fBottom = m_Rect.height();
			return(wRect);
		}
		return(sRenderCursor.CaretSelect(sRight));
	}

	tBool tRenderWordProcess::IsBelowView(const tRenderCursorWord& sRenderCursor) const {
		tInt wCompare = sRenderCursor.CompareLine(m_RenderCursorBottom);
		if (wCompare > 0) return(true);
		// On the bottom line: hidden only when that line is cut by the view.
		return((wCompare == 0) && m_BottomClipped);
	}

	void tRenderWordProcess::ShowCursor() {
		// Layout and resize run for every editor. Only the focused one shows a caret.
		if ((m_Parent == nullptr) || (m_Parent->Window() == nullptr) || (m_Parent->Window()->Focus() != m_Parent)) {
			return;
		}
		if (!m_WordProcess->CursorSelect().Active()) {
			// Visible when its line lies between the top and bottom lines, inclusive.
			if ((m_RenderCursor.CompareLine(m_RenderCursorTop) >= 0) && (m_RenderCursor.CompareLine(m_RenderCursorBottom) <= 0)) {
				SkRect wRect = m_RenderCursor.Caret();
				if (wRect == SkRect{ 0, 0, 0, 0 }) {
					// No line to place the caret on: an editor made without text has no
					// document yet, and a restyle drops the layout until the next paint.
					// Build it now, otherwise the caret would never start.
					InvalidateText();
					if ((m_RenderCursor.CompareLine(m_RenderCursorTop) < 0) || (m_RenderCursor.CompareLine(m_RenderCursorBottom) > 0)) {
						return;
					}
					wRect = m_RenderCursor.Caret();
					if (wRect == SkRect{ 0, 0, 0, 0 }) return;
				}
				wRect.offset(-m_ScrollX, 0);
				tWindow::Instance()->ShowCursor(m_Parent, wRect.fLeft, wRect.fTop, wRect.width(), wRect.height());

			}
			else {
				//assert(false);
			}
		}
		else {
			HideCursor();
		}
	}
	
	void tRenderWordProcess::HideCursor() {
		tWindow::Instance()->HideCursor();
	}

	void tRenderWordProcess::MakeParagraphRender(tRenderCursorWord sRenderCursorTop,
		tRenderCursorWord& sRenderCursorBottom,
		SkPaint* sPaint) {
		// If Empty return ====================================================
		if (m_WordProcess->ParagraphCount() == 0) return;
		// A cut drops paragraphs under the first visible line. Start over at the top.
		if ((sRenderCursorTop.m_Paragraph < 0) || (sRenderCursorTop.m_Paragraph >= tCursorIndex(m_WordProcess->ParagraphCount()))) {
			sRenderCursorTop.GotoTop();
		}
		if ((m_RenderCursorTop.m_Paragraph < 0) || (m_RenderCursorTop.m_Paragraph >= tCursorIndex(m_WordProcess->ParagraphCount()))) {
			m_RenderCursorTop.GotoTop();
		}
		// If not present push EndOfText 
		m_WordProcess->PushEndOfText();

		tRenderCursorWord  wRenderCursor = sRenderCursorTop;
		SkPoint wPos;
		wPos.fX = 0;
		wPos.fY = 0;

		// Set Last good Position
		sRenderCursorBottom = wRenderCursor;
		m_BottomClipped = false;

		tBool  wIsFirstParagraph = true;
		while ((wPos.fY < m_Rect.height()) && (wRenderCursor.m_Paragraph <m_WordProcess->ParagraphCount())) {
			tParagraph* wParagraph = m_WordProcess->Paragraph(wRenderCursor.m_Paragraph);
			if (wParagraph == nullptr) {
				break;
			}
			// Get or Create
			tRenderParagraph* wRenderParagraph = RenderParagraph(wParagraph);
			if (wRenderParagraph== nullptr) {
				// Create and Make Line
				wRenderParagraph=AddRenderParagraph(wParagraph);
				wRenderParagraph->MakeLine(this);
			} else {
				if (wIsFirstParagraph) {
					if (wRenderCursor.m_RenderLine != 0) {
						wRenderParagraph->MakeLine(this);
						// Calculate diff for pararaph (size of line before cursor)..
						wPos.fY += wRenderParagraph->Diff(wRenderCursor);
					}
				}
			}
			wIsFirstParagraph=false;
			// Set Paragraph position (negative is first and m_RenderLine > 0)
			wRenderParagraph->PosY(wPos.fY);

			// Tempo for keep value;
			SkPoint wPosTempo(wPos);

			// Next Paragraph position...
			wPos.fY += wRenderParagraph->Height();

			// Is not end =====================================================
			// Bottom ends on the first line that overflows, or on the last line
			// of the text when everything fits (m_BottomClipped tells which).
			while (wRenderCursor.m_RenderLine < wRenderParagraph->Size()) {
				sRenderCursorBottom = wRenderCursor;
				wPosTempo.fY += wRenderParagraph->RenderLine(wRenderCursor.m_RenderLine)->Height();
				if (wPosTempo.fY > m_Rect.height()) {
					m_BottomClipped = true;
					break;
				}
				wRenderCursor.m_RenderLine++;
			}
			if (m_BottomClipped) {
				break;
			}
			wRenderCursor.m_Paragraph++;
			wRenderCursor.m_RenderLine = 0;
		}
		
    /*
		cout << "--> Top (p:" << sRenderCursorTop.m_Paragraph;
		cout << ",l:" << sRenderCursorTop.m_RenderLine << ") ";
		cout << " Bottom(p:" << sRenderCursorBottom.m_Paragraph;
		cout << ",l:" << sRenderCursorBottom.m_RenderLine << ") " << endl;
	*/
    };

	void tRenderWordProcess::Draw(SkRect sRect, SkCanvas* sCanvas, SkPaint* sPaint) {
		m_Rect = sRect;
		if (m_WordProcess->ParagraphCount() == 0) return;
		// The first visible line can name a paragraph the cut removed.
		if ((m_RenderCursorTop.m_Paragraph < 0) || (m_RenderCursorTop.m_Paragraph >= tCursorIndex(m_WordProcess->ParagraphCount()))) {
			m_RenderCursorTop.GotoTop();
		}
		sCanvas->save();
		sCanvas->translate(-m_ScrollX, 0);
		MakeParagraphRender(m_RenderCursorTop, m_RenderCursorBottom, sPaint);
		// Highlight behind the glyphs so the selected characters stay readable.
		if (m_WordProcess->CursorSelect().Active()) {
			SkRect wRectBegin;
			SkRect wRectEnd;
			if (m_RenderCursor < m_RenderCursorSelect) {
				wRectBegin = GetRectCursor(m_RenderCursor, false);
				wRectEnd = GetRectCursor(m_RenderCursorSelect);
			}
			else {
				wRectBegin = GetRectCursor(m_RenderCursorSelect, false);
				wRectEnd = GetRectCursor(m_RenderCursor);
			}
			SkPaint wPaint;
			wPaint.setColor(SkColorSetARGB(0x99, 0x1A, 0x73, 0xE8));
			wPaint.setStyle(SkPaint::kFill_Style);
			if (wRectBegin.fBottom != wRectEnd.fBottom) {
				SkRect wRect = wRectBegin;
				wRect.fRight = sRect.fRight + m_ScrollX;
				sCanvas->drawRect(wRect, wPaint);
				wRect = sRect;
				wRect.fLeft = sRect.fLeft + m_ScrollX;
				wRect.fRight = sRect.fRight + m_ScrollX;
				wRect.fTop = wRectBegin.fBottom;
				wRect.fBottom = wRectEnd.fTop;
				sCanvas->drawRect(wRect, wPaint);
				wRect = wRectEnd;
				wRect.fLeft = sRect.fLeft + m_ScrollX;
				sCanvas->drawRect(wRect, wPaint);
			}
			else {
				SkRect wRect = wRectBegin;
				wRect.fRight = wRectEnd.fRight;
				if (wRect.fRight < wRect.fLeft) {
					SkScalar wSwap = wRect.fLeft;
					wRect.fLeft = wRect.fRight;
					wRect.fRight = wSwap;
				}
				sCanvas->drawRect(wRect, wPaint);
			}
		}
		tRenderCursorWord wRenderCursor = m_RenderCursorTop;
		while (wRenderCursor.m_Paragraph <= m_RenderCursorBottom.m_Paragraph) {
			tParagraph* wParagraph = m_WordProcess->Paragraph(wRenderCursor.m_Paragraph);
			tRenderParagraph* wRenderParagraph = (wParagraph != nullptr) ? RenderParagraph(wParagraph) : nullptr;
			// Nothing was laid out for this line. Drawing it calls begin() on a null paragraph.
			if (wRenderParagraph == nullptr) {
				break;
			}
			wRenderParagraph->Draw(wRenderCursor,sCanvas, sPaint, m_Parent->Zoom());
			wRenderCursor.m_Paragraph++;
		}
		sCanvas->restore();
	}
	// Event ========================================================================
	tBool  tRenderWordProcess::onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) {
		tRenderCursorWord wRenderCursor(this);
		if (m_Api != nullptr) m_Api->ClearTyping();
		m_Click = true;
		m_DragX = sX;
		m_DragY = sY;
		m_CaretGoal = false;
		m_WordProcess->RazSelect();
		if (SetRenderCursorByPosition(sX + m_ScrollX, sY, wRenderCursor)) {
			m_RenderCursor = wRenderCursor;
			m_RenderCursorSelect = m_RenderCursor;
			m_WordProcess->Cursor(m_RenderCursor.CursorWord());

#ifdef debugword
			cout << "onMouseDown :";
			m_RenderCursor.Debug();
			cout << endl;
#endif

		}
		ShowCursor();
		return(true);
	}

	void tRenderWordProcess::ExtendSelectionTo(SkScalar sX, SkScalar sY) {
		tRenderCursorWord wRenderCursor(this);
		tBool wFound = false;
		if (sY < m_Rect.fTop) {
			// Above the view: the first line shown, at the pointer x.
			wRenderCursor = m_RenderCursorTop;
			wRenderCursor.m_RenderRun = 0;
			wRenderCursor.m_Char = 0;
			wRenderCursor.PlaceAtVisualX(sX + m_ScrollX);
			wFound = true;
		} else if (sY > m_Rect.fBottom) {
			// Below the view: the last line shown, at the pointer x.
			wRenderCursor = m_RenderCursorBottom;
			wRenderCursor.m_RenderRun = 0;
			wRenderCursor.m_Char = 0;
			wRenderCursor.PlaceAtVisualX(sX + m_ScrollX);
			wFound = true;
		} else {
			wFound = SetRenderCursorByPosition(sX + m_ScrollX, sY, wRenderCursor);
		}
		if (!wFound) {
			return;
		}
		if (wRenderCursor != m_RenderCursor) {
			m_RenderCursorSelect = wRenderCursor;
#ifdef debugword
			cout << "onMouseMove :";
			m_RenderCursor.Debug();
			cout << " Select :";
			m_RenderCursorSelect.Debug();
			cout << endl;
#endif
			m_WordProcess->CursorSelect(m_RenderCursorSelect.CursorWord());
			HideCursor();
		}
		else {
			m_WordProcess->RazSelect();
		}
		EnsureHorizontalScroll(wRenderCursor);
	}

	tBool tRenderWordProcess::ScrollOneLine(tBool sDown) {
		// Down stops when the end of the text is entirely in the view.
		if (sDown && !m_BottomClipped) {
			return(false);
		}
		tRenderCursorWord wTop = m_RenderCursorTop;
		if (!wTop.StepLine(sDown)) {
			return(false);
		}
		m_RenderCursorTop = wTop;
		MakeParagraphRender(m_RenderCursorTop, m_RenderCursorBottom, nullptr);
		return(true);
	}

	tBool tRenderWordProcess::Dragging() { return(m_Click); }

	tBool tRenderWordProcess::AutoScrollDrag() {
		if (!m_Click || (m_Rect.height() <= 0)) {
			return(false);
		}
		tBool wDown = false;
		SkScalar wDistance = 0;
		if (m_DragY < m_Rect.fTop) {
			wDistance = m_Rect.fTop - m_DragY;
		} else if (m_DragY > m_Rect.fBottom) {
			wDown = true;
			wDistance = m_DragY - m_Rect.fBottom;
		} else {
			return(false);
		}
		// The farther the pointer is from the view, the faster the text scrolls.
		tInt wLines = 1 + tInt(wDistance / (40 * m_Parent->Zoom()));
		if (wLines > 8) wLines = 8;
		tBool wScrolled = false;
		for (tInt wIndex = 0; wIndex < wLines; wIndex++) {
			if (!ScrollOneLine(wDown)) break;
			wScrolled = true;
		}
		if (wScrolled) {
			// The first or last line shown changed: the selection follows it.
			ExtendSelectionTo(m_DragX, m_DragY);
			m_Parent->InvalidateSelf();
		}
		return(wScrolled);
	}

	tBool  tRenderWordProcess::onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) {
		if (m_Click) {
			m_DragX = sX;
			m_DragY = sY;
			ExtendSelectionTo(sX, sY);
			m_Parent->InvalidateSelf();
		}
		return(true);
	}
	tBool  tRenderWordProcess::onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) {
		if (m_Click) {
			m_Click = false;
			m_Parent->InvalidateSelf();
		}
		//SkRenderCursorWord wRenderCursor(this);
		ShowCursor();
		return(true);
	}



	void tRenderWordProcess::InvalidateText() {
		if (m_WordProcess != nullptr) {
			m_WordProcess->EnsureDocument();
		}
		SkPaint wPaint;
		MakeParagraphRender(m_RenderCursorTop, m_RenderCursorBottom, &wPaint);
		// Set Render Cursor (Very Important)..
		m_RenderCursor.CursorWord(m_WordProcess->Cursor());
#ifdef checkword
		m_WordProcess->Check();
#endif // checkword		
        m_Parent->InvalidateSelf();
	}

	void tRenderWordProcess::ReleaseCaretLayout() {
		if (m_WordProcess == nullptr) return;
		tCursorWord wCaret = m_WordProcess->Cursor();
		if (!wCaret.Active()) return;
		tParagraph* wParagraph = wCaret.Paragraph();
		if (wParagraph != nullptr) DeleteRenderParagraph(wParagraph);
	}

	void tRenderWordProcess::FollowCaret() {
		// The logical caret is the position that editing and undo just wrote.
		// Drop its line so the glyphs are measured again, then project the
		// visual caret from it and bring that line into the window.
		ReleaseCaretLayout();
		InvalidateText();
		// Scroll down only when the cursor line is cut or hidden below the
		// view. Above the top line scrolls the other way.
		if (IsBelowView(m_RenderCursor)) {
			m_RenderCursor.ResetBottomToTop();
			InvalidateText();
		}
		if (m_RenderCursor.CompareLine(m_RenderCursorTop) < 0) {
			m_RenderCursor.ResetTop();
			InvalidateText();
		}
		if (m_WordProcess->CursorSelect().Active())
			SetRenderCursorByCursor(m_WordProcess->CursorSelect(), m_RenderCursorSelect);
		EnsureHorizontalScroll(m_RenderCursor);
		ShowCursor();
	}

	void tRenderWordProcess::InvalidateTextCursor() {
		FollowCaret();
	}

	tBool tRenderWordProcess::CanScrollVertical() {
		if (m_WordProcess == nullptr) return(false);
		EnsureParagraphRender();
		if ((m_RenderCursorTop.m_Paragraph > 0) || (m_RenderCursorTop.m_RenderLine > 0)) return(true);
		return(m_BottomClipped);
	}

	tBool tRenderWordProcess::ScrollView(tInt sLines) {
		if ((sLines == 0) || !CanScrollVertical()) return(false);
		tBool wDown = sLines > 0;
		tInt wCount = wDown ? sLines : -sLines;
		tBool wMoved = false;
		for (tInt wIndex = 0; wIndex < wCount; wIndex++) {
			if (!ScrollOneLine(wDown)) break;
			wMoved = true;
		}
		if (wMoved && (m_Parent != nullptr)) {
			tBool wOnScreen = (m_RenderCursor.CompareLine(m_RenderCursorTop) >= 0) && !IsBelowView(m_RenderCursor);
			if (wOnScreen) ShowCursor();
			else HideCursor();
			m_Parent->InvalidateSelf();
		}
		return(wMoved);
	}

	tBool tRenderWordProcess::ScrollPixels(SkScalar sDeltaY) {
		if (!CanScrollVertical()) return(false);
		m_WheelCarry += sDeltaY;
		SkScalar wLine = 18;
		if (m_Parent != nullptr) wLine *= m_Parent->Zoom();
		tParagraph* wParagraph = m_WordProcess->Paragraph(m_RenderCursorTop.m_Paragraph);
		tRenderParagraph* wRender = (wParagraph != nullptr) ? RenderParagraph(wParagraph) : nullptr;
		if ((wRender != nullptr) && (wRender->Size() > 0)) {
			tCursorIndex wLineIndex = m_RenderCursorTop.m_RenderLine;
			if (wLineIndex < 0) wLineIndex = 0;
			if (wLineIndex >= tCursorIndex(wRender->Size())) wLineIndex = tCursorIndex(wRender->Size()) - 1;
			SkScalar wHeight = wRender->RenderLine(wLineIndex)->Height();
			if (wHeight > 1) wLine = wHeight;
		}
		if (wLine < 1) wLine = 1;
		// A positive pixel delta moves toward the start, matching a positive wheel notch.
		tInt wLines = 0;
		while (m_WheelCarry >= wLine) {
			m_WheelCarry -= wLine;
			wLines -= 1;
		}
		while (m_WheelCarry <= -wLine) {
			m_WheelCarry += wLine;
			wLines += 1;
		}
		if (wLines != 0) ScrollView(wLines);
		return(true);
	}


	tBool tRenderWordProcess::ShortcutHeld() const {
#ifdef __APPLE__
		return(m_Ctrl || m_Command);
#else
		return(m_Ctrl);
#endif
	}

	tBool tRenderWordProcess::Shortcut(t16Char sChar, skui::ModifierKey sModifierKey) {
		tBool wShift = m_Shift || ((static_cast<int>(sModifierKey) & static_cast<int>(skui::ModifierKey::kShift)) != 0);
		switch (sChar) {
		case u'a': case u'A': return(SelectAll());
		case u'c': case u'C': Copy(); return(true);
		case u'x': case u'X': Cut(); return(true);
		case u'v': case u'V': Paste(); return(true);
		case u'y': case u'Y': {
			m_Api->Redo();
			InvalidateTextCursor();
			return(true);
		}
		case u'z': case u'Z': {
			// Command+Shift+Z arrives as 'Z'. Without this it undoes again.
			if (wShift) {
				m_Api->Redo();
			} else {
				m_Api->Undo();
			}
			InvalidateTextCursor();
			return(true);
		}
		default: return(false);
		}
	}

	tBool tRenderWordProcess::SelectAll() {
		if ((m_WordProcess == nullptr) || (m_WordProcess->ParagraphCount() == 0)) return(false);
		m_CaretGoal = false;
		if (m_Api != nullptr) m_Api->ClearTyping();
		tCursorWord wBegin(m_WordProcess);
		wBegin.GotoTop();
		tCursorWord wEnd(m_WordProcess);
		wEnd.GotoEnd();
		m_WordProcess->Cursor(wBegin);
		m_WordProcess->CursorSelect(wEnd);
		m_RenderCursor.GotoTop();
		m_RenderCursorSelect.GotoEnd();
		// Bring the first line on screen so the highlight is visible.
		m_RenderCursor.ResetTop();
		HideCursor();
		if (m_Parent != nullptr) m_Parent->InvalidateSelf();
		return(true);
	}

	tBool tRenderWordProcess::Copy() {
		if (!m_WordProcess->CursorSelect().Active()) return(false);
		if (m_RenderCursor == m_RenderCursorSelect) return(false);
		tString wXml = tWordXml::Write(m_WordProcess, m_RenderCursor.CursorWord(), m_RenderCursorSelect.CursorWord());
		if (wXml.empty()) return(false);
		// The <word> fragment stays in the process. Other applications get the text.
		tString wPlain = tWordXml::PlainText(m_WordProcess, m_RenderCursor.CursorWord(), m_RenderCursorSelect.CursorWord());
		tApplication::Instance()->Clipboard()->Set(wXml, wPlain);
		return(true);
	}

	tBool tRenderWordProcess::Cut() {
		if (!Copy()) return(false);
		m_CaretGoal = false;
		tUndoWordDelete* wUndo = new tUndoWordDelete(m_RenderCursor.CursorWord(),
			m_RenderCursorSelect.CursorWord(),
			m_RenderCursorTop.CursorWord(),
			false);
		m_Api->Do(wUndo);
		InvalidateTextCursor();
		return(true);
	}

	tBool tRenderWordProcess::Paste() {
		tClipboard* wClipboard = tApplication::Instance()->Clipboard();
		// Another application may have copied since our last copy.
		wClipboard->Refresh();
		tString wClip = wClipboard->Text();
		// Only a <word> fragment is read as formatted text. Another payload (cells of a
		// spreadsheet) is pasted as its plain text.
		if (!(wClip.size() >= 5 && wClip.compare(0, 5, "<word") == 0)) {
			wClip = wClipboard->PlainText();
		}
		if (wClip.empty()) return(false);

		// Every character is applied now, then stored in one paste step.
		// The first character still replaces the selection.
		tUndoWordPaste* wPaste = new tUndoWordPaste();
		tCursorWord wCursorSelect(m_WordProcess);
		wCursorSelect.SetInactive();
		if (m_WordProcess->CursorSelect().Active()) wCursorSelect = m_RenderCursorSelect.CursorWord();
		tCursorWord wCursor = m_RenderCursor.CursorWord();
		tCursorWord wCursorTop = m_RenderCursorTop.CursorWord();
		auto wInsert = [&](t16Char sChar, tWordFormat* sFormat) {
			tUndoWordInsert* wUndo = new tUndoWordInsert(wCursor, wCursorSelect, wCursorTop, sChar, sFormat);
			wUndo->Do();
			wPaste->Push(wUndo);
			wCursor = m_WordProcess->Cursor();
			wCursorSelect.SetInactive();
		};

		// A copy from this editor is a <word> fragment. Anything else stays plain text.
		if (wClip.size() >= 5 && wClip.compare(0, 5, "<word") == 0) {
			tWordFormat* wTyping = (m_Api != nullptr) ? m_Api->TypingFormat() : nullptr;
			if (wTyping == nullptr) wTyping = m_WordProcess->DefaultFormat();
			tParagraphVector wParagraphs;
			if (!tWordXml::Read(wClip, wParagraphs, wTyping)) {
				delete wPaste;
				return(false);
			}
			for (tSize wIndex = 0; wIndex < wParagraphs.size(); wIndex++) {
				tParagraph* wSource = wParagraphs[wIndex];
				tParagraph* wDest = wCursor.Paragraph();
				if (wDest != nullptr && wSource != nullptr) {
					wDest->TextAlign(wSource->TextAlign());
					wDest->LineHeight(wSource->LineHeight());
				}
				if (wSource != nullptr) {
					for (tSize wRunIndex = 0; wRunIndex < wSource->Size(); wRunIndex++) {
						tRun* wRun = wSource->Run(wRunIndex);
						if (wRun == nullptr) continue;
						if (wRun->TypeRun() == tTypeRun::Return || wRun->TypeRun() == tTypeRun::EndOfText) continue;
						t16String wRunText = wRun->String();
						if (wRun->TypeRun() == tTypeRun::Space) wRunText = t16String(1, kSpace);
						if (wRun->TypeRun() == tTypeRun::Tab) wRunText = t16String(1, m_AllowTab ? kTab : kSpace);
						for (t16Char wChar : wRunText) {
							if (wChar == u'\r') continue;
							wInsert(wChar, wRun->WordFormat());
						}
					}
				}
				if (wIndex + 1 < wParagraphs.size() && m_AllowReturn) {
					wInsert(kReturn, wTyping);
				}
			}
			for (auto wParagraph : wParagraphs) delete wParagraph;
		} else {
			t16String wText = Utf8ToUtf16(wClip);
			for (t16Char wChar : wText) {
				if (wChar == u'\r') continue;
				if ((wChar == u'\n') && !m_AllowReturn) continue;
				// A pasted tab stays a space when the editor keeps Tab for the focus.
				if ((wChar == kTab) && !m_AllowTab) wChar = kSpace;
				tWordFormat* wTyping = (m_Api != nullptr) ? m_Api->TypingFormat() : nullptr;
				wInsert(wChar, wTyping);
			}
		}

		if (wPaste->Empty()) {
			delete wPaste;
			return(false);
		}
		m_CaretGoal = false;
		m_Api->Do(wPaste);
		InvalidateTextCursor();
		return(true);
	}

	tBool tRenderWordProcess::IndentSelection() {
		if ((m_WordProcess == nullptr) || (m_Api == nullptr)) return(false);
		tCursorWord wCaret = m_RenderCursor.CursorWord();
		tCursorWord wSelect = m_WordProcess->CursorSelect();
		if (!wSelect.Active() || (wCaret == wSelect)) return(false);
		wSelect = m_RenderCursorSelect.CursorWord();
		if (wCaret == wSelect) return(false);

		tCursorWord wBegin = (wSelect < wCaret) ? wSelect : wCaret;
		tCursorWord wEnd = (wSelect < wCaret) ? wCaret : wSelect;
		tCursorIndex wFirst = wBegin.m_Paragraph;
		tCursorIndex wLast = wEnd.m_Paragraph;
		// The end cursor is the first character outside the selection.
		if ((wLast > wFirst) && wEnd.BeginParagraph()) wLast--;
		if (wFirst < 0) return(false);
		tCursorIndex wCount = tCursorIndex(m_WordProcess->ParagraphCount());
		if (wLast >= wCount) wLast = wCount - 1;
		if (wLast < wFirst) return(false);

		tCursorWord wNone(m_WordProcess);
		wNone.SetInactive();
		tCursorWord wTop = m_RenderCursorTop.CursorWord();
		tUndoWordPaste* wPaste = new tUndoWordPaste();
		for (tCursorIndex wIndex = wFirst; wIndex <= wLast; wIndex++) {
			tCursorWord wAt(m_WordProcess, wIndex, 0, 0);
			tParagraph* wParagraph = wAt.Paragraph();
			if (wParagraph == nullptr) continue;
			tWordFormat* wFormat = nullptr;
			if ((wParagraph->Size() > 0) && (wParagraph->Run(0) != nullptr)) {
				wFormat = wParagraph->Run(0)->WordFormat();
			}
			// An inactive selection cursor: the insert must not delete the paragraph.
			tUndoWordInsert* wUndo = new tUndoWordInsert(wAt, wNone, wTop, kTab, wFormat);
			wUndo->Do();
			wPaste->Push(wUndo);
		}
		if (wPaste->Empty()) {
			delete wPaste;
			return(false);
		}
		m_Api->Do(wPaste);

		// The new tab is run 0. The text that was selected moved one run to the right.
		auto wShift = [](tCursorWord sCursor, tCursorIndex sFirst, tCursorIndex sLast) {
			if ((sCursor.m_Paragraph >= sFirst) && (sCursor.m_Paragraph <= sLast)) {
				sCursor.m_Run += 1;
				tParagraph* wParagraph = sCursor.Paragraph();
				if ((wParagraph != nullptr) && (sCursor.m_Run >= tCursorIndex(wParagraph->Size()))) {
					sCursor.m_Run = tCursorIndex(wParagraph->Size()) - 1;
					if (sCursor.m_Run < 0) sCursor.m_Run = 0;
					sCursor.m_Char = 0;
				}
			}
			return sCursor;
		};
		m_WordProcess->Cursor(wShift(wCaret, wFirst, wLast));
		m_WordProcess->CursorSelect(wShift(wSelect, wFirst, wLast));
		InvalidateTextCursor();
		return(true);
	}

	tBool tRenderWordProcess::Outdent() {
		if ((m_WordProcess == nullptr) || (m_Api == nullptr)) return(false);
		tCursorWord wCaret = m_RenderCursor.CursorWord();
		if (!wCaret.Active()) return(false);
		tCursorWord wSelect = m_WordProcess->CursorSelect();
		tBool wHasSelection = false;
		if (wSelect.Active()) {
			wSelect = m_RenderCursorSelect.CursorWord();
			wHasSelection = !(wCaret == wSelect);
		}
		tCursorWord wBegin = wCaret;
		tCursorWord wEnd = wCaret;
		if (wHasSelection) {
			wBegin = (wSelect < wCaret) ? wSelect : wCaret;
			wEnd = (wSelect < wCaret) ? wCaret : wSelect;
		}
		tCursorIndex wFirst = wBegin.m_Paragraph;
		tCursorIndex wLast = wEnd.m_Paragraph;
		if (wHasSelection && (wLast > wFirst) && wEnd.BeginParagraph()) wLast--;
		if (wFirst < 0) return(false);
		tCursorIndex wCount = tCursorIndex(m_WordProcess->ParagraphCount());
		if (wLast >= wCount) wLast = wCount - 1;
		if (wLast < wFirst) return(false);

		tCursorWord wNone(m_WordProcess);
		wNone.SetInactive();
		tCursorWord wTop = m_RenderCursorTop.CursorWord();
		tUndoWordPaste* wPaste = new tUndoWordPaste();
		std::vector<tInt> wRemoved(tSize(wLast - wFirst + 1), 0);
		for (tCursorIndex wIndex = wFirst; wIndex <= wLast; wIndex++) {
			tCursorWord wAt(m_WordProcess, wIndex, 0, 0);
			tRun* wRun = wAt.Run();
			if (wRun == nullptr) continue;
			tInt wCountRemoved = 0;
			if (wRun->TypeRun() == tTypeRun::Tab) {
				tUndoWordDelete* wUndo = new tUndoWordDelete(wAt, wNone, wTop, false);
				if (wUndo->Do()) {
					wPaste->Push(wUndo);
					wCountRemoved = 1;
				} else {
					delete wUndo;
				}
			} else {
				// Leading spaces only, and only one indent (the same width as a tab stop).
				while (wCountRemoved < Cst_TabSpaces) {
					wAt = tCursorWord(m_WordProcess, wIndex, 0, 0);
					wRun = wAt.Run();
					if ((wRun == nullptr) || (wRun->TypeRun() != tTypeRun::Space)) break;
					tUndoWordDelete* wUndo = new tUndoWordDelete(wAt, wNone, wTop, false);
					if (!wUndo->Do()) {
						delete wUndo;
						break;
					}
					wPaste->Push(wUndo);
					wCountRemoved++;
				}
			}
			wRemoved[tSize(wIndex - wFirst)] = wCountRemoved;
		}
		if (wPaste->Empty()) {
			delete wPaste;
			return(false);
		}
		m_Api->Do(wPaste);

		auto wShift = [&](tCursorWord sCursor) {
			if (!sCursor.Active()) return sCursor;
			if ((sCursor.m_Paragraph < wFirst) || (sCursor.m_Paragraph > wLast)) return sCursor;
			tInt wCountRemoved = wRemoved[tSize(sCursor.m_Paragraph - wFirst)];
			if (wCountRemoved <= 0) return sCursor;
			if (sCursor.m_Run < wCountRemoved) {
				sCursor.m_Run = 0;
				sCursor.m_Char = 0;
			} else {
				sCursor.m_Run -= wCountRemoved;
			}
			return sCursor;
		};
		m_WordProcess->Cursor(wShift(wCaret));
		if (wHasSelection) m_WordProcess->CursorSelect(wShift(wSelect));
		InvalidateTextCursor();
		return(true);
	}

	tBool  tRenderWordProcess::onChar(t16Char sChar, skui::ModifierKey sModifierKey) {
		m_CaretGoal = false;
		// The caret and the view line exist before the insert undo stores them.
		if (m_WordProcess != nullptr) {
			m_WordProcess->EnsureDocument();
			if (m_WordProcess->Cursor().Run() == nullptr) {
				tCursorWord wStart(m_WordProcess, 0, 0, 0);
				m_WordProcess->Cursor(wStart);
				SetRenderCursorByCursor(wStart, m_RenderCursor);
			}
		}
		// Return \n ==========================================================
		if ((sChar == u'\r') || (sChar == u'\n')) return(true);
		// Tab ==================================================================
		if ((sChar == kTab) && !m_AllowTab) return(true);
		// A selected paragraph stays. Tab indents it instead of replacing it.
		if ((sChar == kTab) && m_WordProcess->CursorSelect().Active() && IndentSelection()) return(true);
		if (ShortcutHeld()) {
#ifdef __APPLE__
			// macOS key codes are physical (AZERTY: Z sits on the W key), so
			// shortcuts are resolved here from the character, not in onKey.
			Shortcut(sChar, sModifierKey);
#endif
			// Never insert the character of a shortcut.
			return(true);
		}

#ifdef __APPLE__
        if (sChar == 0x007F) return(true); // BackSpace
        
        // Function keys (arrows, Home, End, Page Up/Down, F1..) come as
        // private-use characters 0xF700-0xF8FF. They are never text.
        if ((sChar >= 0xF700) && (sChar <= 0xF8FF)) return(true);
#else
        // Back space 
		if (sChar == '\b') return(true);
		// Delete (not apple)
		if (sChar == '\x1b') return(true);

#endif
		tCursorWord wCursorSelect(m_WordProcess);
		wCursorSelect.SetInactive();
		if (m_WordProcess->CursorSelect().Active()) wCursorSelect = m_RenderCursorSelect.CursorWord();

		tWordFormat* wTyping = (m_Api != nullptr) ? m_Api->TypingFormat() : nullptr;
		tUndoWordInsert* wUndo = new tUndoWordInsert(m_RenderCursor.CursorWord(), wCursorSelect, CursorTop(), sChar, wTyping);
		m_Api->Do(wUndo);
		InvalidateTextCursor();
		return(true);
	}


	tBool   tRenderWordProcess::onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) {
		tBool  wOk=false;

		// Shift Ctrl Command
		if (sState == skui::InputState::kDown) {
			switch (sKey) {
#ifdef __APPLE__
            case skui::Key::kSuper: m_Command = true; break;
#endif //__APPLE__
            case skui::Key::kShift: m_Shift = true; break;
			case skui::Key::kCtrl: m_Ctrl = true; break;
			default: break;
			}
		}

        if (sState == skui::InputState::kUp) {
			switch (sKey) {
#ifdef __APPLE__
			case skui::Key::kSuper: m_Command = false; break;
#endif //__APPLE__
			case skui::Key::kShift: m_Shift = false; break;
			case skui::Key::kCtrl: m_Ctrl = false; break;
			default: break;
			}
		}

		if (sState == skui::InputState::kDown) {
            /*
			tString wModifierKeyStr="";
            switch(sModifierKey) {
                case skui::ModifierKey::kShift : wModifierKeyStr="Shift"; break;
                case skui::ModifierKey::kFirstPress : wModifierKeyStr="FirstPress"; break;
                case skui::ModifierKey::kControl : wModifierKeyStr="Control"; break;
                case skui::ModifierKey::kOption : wModifierKeyStr="Option"; break;
                case skui::ModifierKey::kCommand : wModifierKeyStr="Command"; break;
                case skui::ModifierKey::kNone : wModifierKeyStr="None"; break;
            }
            tString wKeyStr="";
            switch (sKey) {
                case  skui::Key::kDown: wKeyStr="Down"; break;
                case  skui::Key::kUp: wKeyStr="Up"; break;
                case  skui::Key::kLeft: wKeyStr="Left"; break;
                case  skui::Key::kRight: wKeyStr="Right"; break;
                default: wKeyStr="Down"; break;
            }
            cout << "Key " << wModifierKeyStr << " Value:" << wKeyStr << endl;
			*/
			tRenderCursorWord* wRenderCursor=&m_RenderCursor;
			switch (sKey) {
			case  skui::Key::kDown:
			case  skui::Key::kUp:
			case  skui::Key::kRight:
			case  skui::Key::kLeft:
			case  skui::Key::kPageDown:
			case  skui::Key::kPageUp: {
				if (m_Api != nullptr) m_Api->ClearTyping();
				if (m_Shift) {
					wRenderCursor = &m_RenderCursorSelect;
					if (!m_WordProcess->CursorSelect().Active()) {
						m_WordProcess->CursorSelect(m_RenderCursor.CursorWord());
						m_RenderCursorSelect = m_RenderCursor;
						HideCursor();
					}
				} else {
					if (m_WordProcess->CursorSelect().Active()) {
						m_WordProcess->RazSelect();
						m_RenderCursor = m_RenderCursorSelect;
						m_Parent->InvalidateSelf();
					}
				}
				break;
			}
			default: break;
			}

			switch (sKey) {
			case  skui::Key::kEscape: {
				if (m_WordProcess->CursorSelect().Active()) {
					m_WordProcess->RazSelect();
					wOk=true;
					m_Parent->InvalidateSelf();
				}
				break;
			}
			case  skui::Key::kOK: {
				m_CaretGoal = false;
				if (!m_AllowReturn) {
					return(true);
				}
				t16Char wChar = kReturn;
				tCursorWord wCursorSelect(m_WordProcess);
				wCursorSelect.SetInactive(); 
				if (m_WordProcess->CursorSelect().Active()) wCursorSelect = m_RenderCursorSelect.CursorWord();
				tUndoWordInsert* wUndo = new tUndoWordInsert(m_RenderCursor.CursorWord(),
					wCursorSelect,
					m_RenderCursorTop.CursorWord(),
					wChar,
					(m_Api != nullptr) ? m_Api->TypingFormat() : nullptr);
				
				m_Api->Do(wUndo);
				InvalidateTextCursor();
				return(true);
				break;
			}
			case  skui::Key::kDelete:
			case  skui::Key::kBack: {
				m_CaretGoal = false;
				tCursorWord wCursorSelect(m_WordProcess);
				if (m_WordProcess->CursorSelect().Active()) {
					wCursorSelect=m_RenderCursorSelect.CursorWord();
				}
				tUndoWordDelete* wUndo = new tUndoWordDelete(m_RenderCursor.CursorWord(),
					wCursorSelect, 
					m_RenderCursorTop.CursorWord(),
					sKey == skui::Key::kBack);
				
				m_Api->Do(wUndo);
				InvalidateTextCursor();
				break;
			}
			case  skui::Key::kDown: {
				if (!m_CaretGoal) {
					m_CaretGoal = true;
					m_CaretGoalX = wRenderCursor->Caret().fLeft;
				}
				wOk = wRenderCursor->LineNext();
				if (wOk) {
					wRenderCursor->PlaceAtVisualX(m_CaretGoalX);
				}
				break;
			}
			case  skui::Key::kUp: {
				if (!m_CaretGoal) {
					m_CaretGoal = true;
					m_CaretGoalX = wRenderCursor->Caret().fLeft;
				}
				wOk = wRenderCursor->LinePrec(false);
				if (wOk) {
					wRenderCursor->PlaceAtVisualX(m_CaretGoalX);
				}
				break;
			}
			// Page Up / Page Down. macOS laptops send the same keys for Fn+Up and Fn+Down.
			case  skui::Key::kPageDown: {
				if (!m_CaretGoal) {
					m_CaretGoal = true;
					m_CaretGoalX = wRenderCursor->Caret().fLeft;
				}
				wOk = wRenderCursor->PageNext();
				if (wOk) {
					wRenderCursor->PlaceAtVisualX(m_CaretGoalX);
				}
				break;
			}
			case  skui::Key::kPageUp: {
				if (!m_CaretGoal) {
					m_CaretGoal = true;
					m_CaretGoalX = wRenderCursor->Caret().fLeft;
				}
				wOk = wRenderCursor->PagePrec();
				if (wOk) {
					wRenderCursor->PlaceAtVisualX(m_CaretGoalX);
				}
				break;
			}
			case skui::Key::kRight: {
				m_CaretGoal = false;
				// The arrow event carries Control even when the modifier key arrived first.
				if (m_Ctrl || ((static_cast<int>(sModifierKey) & static_cast<int>(skui::ModifierKey::kControl)) != 0)) {
					wOk = wRenderCursor->WordRight();
				} else {
					wOk = wRenderCursor->CharRight();
				}
				break;
			}
			case skui::Key::kLeft: {
				m_CaretGoal = false;
				if (m_Ctrl || ((static_cast<int>(sModifierKey) & static_cast<int>(skui::ModifierKey::kControl)) != 0)) {
					wOk = wRenderCursor->WordLeft();
				} else {
					wOk = wRenderCursor->CharLeft();
				}
				break;
			}
			case skui::Key::kA:
			case skui::Key::kC:
			case skui::Key::kV:
			case skui::Key::kX:
			case skui::Key::kY:
			case skui::Key::kZ: {
				if (ShortcutHeld()) {
#ifndef __APPLE__
					// Virtual keys follow the keyboard layout here: act on the key.
					t16Char wChar = u'\0';
					switch (sKey) {
					case skui::Key::kA: wChar = u'a'; break;
					case skui::Key::kC: wChar = u'c'; break;
					case skui::Key::kV: wChar = u'v'; break;
					case skui::Key::kX: wChar = u'x'; break;
					case skui::Key::kY: wChar = u'y'; break;
					case skui::Key::kZ: wChar = u'z'; break;
					default: break;
					}
					Shortcut(wChar, sModifierKey);
#endif
					// On Apple onChar runs the shortcut from the character.
					return(true);
				}
				break;
			}
			default: break;
			}
			if (wOk) {
				// Set WordProcess cursor
				if (!m_WordProcess->CursorSelect().Active()) {
					m_WordProcess->Cursor(m_RenderCursor.CursorWord());
					// Keep the caret in view when the line is not wrapped.
					EnsureHorizontalScroll(m_RenderCursor);
					ShowCursor();
				} else {
					m_WordProcess->CursorSelect(wRenderCursor->CursorWord());
					// Follow the moving end of the selection.
					EnsureHorizontalScroll(*wRenderCursor);
					m_Parent->InvalidateSelf();
				}
			}
			// Arrows belong to the editor even when the caret cannot move
			// (start or end of text): the window must not move the focus.
			switch (sKey) {
			case skui::Key::kDown:
			case skui::Key::kUp:
			case skui::Key::kRight:
			case skui::Key::kLeft:
			case skui::Key::kPageDown:
			case skui::Key::kPageUp:
				wOk = true;
				break;
			default: break;
			}
		}
#ifdef debugword
		m_WordProcess->Cursor().Debug();
#endif // debugword

		return(wOk);
	};

	tBool  tRenderWordProcess::onResize(SkScalar sWidth, SkScalar sHeight) {
		m_Rect = m_Parent->PaddingRect(); // Padding Rect 
		ClearParagrahRender();
		InvalidateText();
		SetRenderCursorByCursor(m_WordProcess->Cursor(), m_RenderCursor);
		if (m_WordProcess->CursorSelect().Active())
			SetRenderCursorByCursor(m_WordProcess->CursorSelect(), m_RenderCursorSelect);
		EnsureHorizontalScroll(m_RenderCursor);
		ShowCursor();
		return(true);
	}

	
#ifdef checkword
	void tRenderWordProcess::Check() {
		for (auto wParagraph : m_RenderParagraphMap) {
			tRenderParagraph* wRenderParagraph = wParagraph.second;
			tParagraph* wParagraphTest = wRenderParagraph->Paragraph();
			// Verify Original
			assert(wParagraphTest != nullptr);
			assert(wParagraphTest == m_WordProcess->Paragraph(wParagraphTest->NumParagraph()));

			wRenderParagraph->Check();
		}
	}
#endif

}; // end of name space


