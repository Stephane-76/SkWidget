//=============================================================================
// SkWord API
//=============================================================================
#include "../include/SkWordApi.hpp"

namespace SkWord {

	tkWordApi::tkWordApi(tWordProcess* sWord, tRenderWordProcess* sRender) : tClass(),
		m_Word(sWord),
		m_Render(sRender),
		m_Typing(nullptr) {
	}

	tkWordApi::~tkWordApi() {
		ClearTyping();
	}

	tBool tkWordApi::Do(SkRoot::tUndo* sUndo) {
		return(tApplication::Instance()->Do(sUndo));
	}

	void tkWordApi::Undo() {
		tApplication::Instance()->Undo();
	}

	void tkWordApi::Redo() {
		tApplication::Instance()->Redo();
	}

	tWordFormat* tkWordApi::CaretFormat() {
		if (m_Typing != nullptr) return(m_Typing);
		if (m_Word == nullptr) return(nullptr);
		tCursorWord wCursor = m_Word->Cursor();
		if (wCursor.Active()) {
			tRun* wRun = wCursor.Run();
			if ((wRun != nullptr) && (wRun->WordFormat() != nullptr)) return(wRun->WordFormat());
		}
		return(m_Word->DefaultFormat());
	}

	tBool tkWordApi::HasSelection() {
		if (m_Word == nullptr) return(false);
		tCursorWord wCaret = m_Word->Cursor();
		tCursorWord wSelect = m_Word->CursorSelect();
		if (!wCaret.Active() || !wSelect.Active()) return(false);
		return(!(wCaret == wSelect));
	}

	tCursorWord tkWordApi::FocusCursor() {
		if (m_Word == nullptr) return(tCursorWord(nullptr));
		tCursorWord wCaret = m_Word->Cursor();
		if (!HasSelection()) return(wCaret);
		tCursorWord wSelect = m_Word->CursorSelect();
		// The greater cursor is the first character outside the highlight.
		// Reading it reports the run the caret is about to enter, which still
		// has the previous face while the selection itself has already changed.
		if (wSelect > wCaret) {
			tCursorWord wInside = wSelect;
			if (wInside.Left() && !(wInside < wCaret)) return(wInside);
			return(wCaret);
		}
		return(wSelect);
	}

	tWordFormat* tkWordApi::FocusFormat() {
		if ((m_Typing != nullptr) && !HasSelection()) return(m_Typing);
		tCursorWord wCursor = FocusCursor();
		if (wCursor.Active()) {
			tRun* wRun = wCursor.Run();
			if ((wRun != nullptr) && (wRun->WordFormat() != nullptr)) return(wRun->WordFormat());
		}
		return(CaretFormat());
	}

	tWordFormat* tkWordApi::CurrentFormat() {
		if ((m_Word != nullptr) && HasSelection()) {
			tCursorWord wCaret = m_Word->Cursor();
			tCursorWord wSelect = m_Word->CursorSelect();
			tCursorWord wBegin = (wSelect < wCaret) ? wSelect : wCaret;
			tRun* wRun = wBegin.Run();
			if ((wRun != nullptr) && (wRun->WordFormat() != nullptr)) return(wRun->WordFormat());
		}
		return(CaretFormat());
	}

	void tkWordApi::TypingFormat(tWordFormat* sFormat) {
		if (m_Typing == sFormat) return;
		if (m_Typing != nullptr) tWordFormats::Instance()->Delete(m_Typing);
		m_Typing = sFormat;
		if (m_Typing != nullptr) m_Typing->Inc();
	}

	void tkWordApi::ClearTyping() {
		if (m_Typing == nullptr) return;
		tWordFormats::Instance()->Delete(m_Typing);
		m_Typing = nullptr;
	}

	tWordFormat* tkWordApi::TypingFormat() { return(m_Typing); }

	void tkWordApi::Apply(tWordFormatAxis sAxis, tString sName, tUnitCss sSize, tInt sWeight, tBool sItalic, tBool sUnderline, tBool sStrike) {
		if (m_Word == nullptr) return;
		tWordFormat* wBase = CurrentFormat();
		tWordFormat* wNext = MapWordFormat(wBase, sAxis, sName, sSize, sWeight, sItalic, sUnderline, sStrike);
		TypingFormat(wNext);
		tWordFormats::Instance()->Delete(wNext);
		if (!HasSelection()) return;

		tCursorWord wTop(m_Word);
		wTop.Initialize();
		if (m_Render != nullptr) wTop = m_Render->CursorTop();
		tUndoWordFormat* wUndo = new tUndoWordFormat(m_Word->Cursor(), m_Word->CursorSelect(), wTop,
			sAxis, sName, sSize, sWeight, sItalic, sUnderline, sStrike);
		Do(wUndo);
		if (m_Render != nullptr) m_Render->InvalidateTextCursor();
	}

	void tkWordApi::FontName(tString sName) {
		if (sName == "") return;
		Apply(tWordFormatAxis::Name, sName, tUnitCss(), 400, false, false, false);
	}

	void tkWordApi::FontSize(tUnitCss sSize) {
		if (sSize.Empty() || (sSize.Points() <= 0)) return;
		Apply(tWordFormatAxis::Size, "", sSize, 400, false, false, false);
	}

	tUnitCss tkWordApi::FontSize() {
		tWordFormat* wFormat = FocusFormat();
		if (wFormat == nullptr) return(tUnitCss(14, tUnitMetrics::points));
		return(wFormat->FontSize());
	}

	tString tkWordApi::FontName() {
		tWordFormat* wFormat = FocusFormat();
		if (wFormat == nullptr) return("Arial");
		return(wFormat->FontName());
	}

	void tkWordApi::Bold(tBool sBold) {
		Apply(tWordFormatAxis::Weight, "", tUnitCss(), sBold ? 700 : 400, false, false, false);
	}

	tBool tkWordApi::Bold() {
		tWordFormat* wFormat = FocusFormat();
		return((wFormat != nullptr) && (wFormat->Weight() >= 600));
	}

	void tkWordApi::Italic(tBool sItalic) {
		Apply(tWordFormatAxis::Italic, "", tUnitCss(), 400, sItalic, false, false);
	}

	tBool tkWordApi::Italic() {
		tWordFormat* wFormat = FocusFormat();
		return((wFormat != nullptr) && (wFormat->FontStyle() == tFontStyle::italic));
	}

	void tkWordApi::Underline(tBool sUnderline) {
		Apply(tWordFormatAxis::Underline, "", tUnitCss(), 400, false, sUnderline, false);
	}

	tBool tkWordApi::Underline() {
		tWordFormat* wFormat = FocusFormat();
		return((wFormat != nullptr) && wFormat->Underline());
	}

	void tkWordApi::Strike(tBool sStrike) {
		Apply(tWordFormatAxis::Strike, "", tUnitCss(), 400, false, false, sStrike);
	}

	tBool tkWordApi::Strike() {
		tWordFormat* wFormat = FocusFormat();
		return((wFormat != nullptr) && wFormat->Strike());
	}

	void tkWordApi::Align(tTextAlign sAlign) {
		if (m_Word == nullptr) return;
		if ((sAlign != tTextAlign::left) && (sAlign != tTextAlign::center) && (sAlign != tTextAlign::right)) return;
		tCursorWord wCaret = m_Word->Cursor();
		if (!wCaret.Active()) return;
		tCursorIndex wFirst = wCaret.m_Paragraph;
		tCursorIndex wLast = wFirst;
		tCursorWord wSelect = m_Word->CursorSelect();
		if (HasSelection()) {
			tCursorWord wBegin = (wSelect < wCaret) ? wSelect : wCaret;
			tCursorWord wEnd = (wSelect < wCaret) ? wCaret : wSelect;
			wFirst = wBegin.m_Paragraph;
			wLast = wEnd.m_Paragraph;
			// The end cursor is the first character outside the selection.
			if ((wLast > wFirst) && wEnd.BeginParagraph()) wLast--;
		}
		tCursorWord wTop(m_Word);
		wTop.Initialize();
		if (m_Render != nullptr) wTop = m_Render->CursorTop();
		tUndoWordAlign* wUndo = new tUndoWordAlign(wCaret, wSelect, wTop, wFirst, wLast, sAlign);
		Do(wUndo);
		if (m_Render != nullptr) m_Render->InvalidateTextCursor();
	}

	tTextAlign tkWordApi::Align() {
		if (m_Word == nullptr) return(tTextAlign::left);
		tCursorWord wCaret = FocusCursor();
		if (!wCaret.Active()) return(tTextAlign::left);
		tParagraph* wParagraph = wCaret.Paragraph();
		if (wParagraph == nullptr) return(tTextAlign::left);
		tTextAlign wAlign = wParagraph->TextAlign();
		if ((wAlign == tTextAlign::center) || (wAlign == tTextAlign::right)) return(wAlign);
		return(tTextAlign::left);
	}

} // end of namespace
