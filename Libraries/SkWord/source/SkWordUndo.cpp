//=============================================================================
// SkWord Undo Redo
//=============================================================================
#ifndef SkWordUndoRedoSp_hpp
#define SkWordUndoRedoSp_hpp

#include "../include/SkWordUndo.hpp"
using namespace SkRoot;

namespace SkWord {
	// Ancestor Undo Redo for word
	tUndoWord::tUndoWord(tCursorWord sCursor, tCursorWord sCursorSelect, tCursorWord sCursorTop) : tUndo(),
		m_Cursor(sCursor),
		m_CursorSelect(sCursorSelect),
		m_CursorTop(sCursorTop)
#ifdef checkword
		, m_WordProcess(nullptr)
#endif
	{}

	tUndoWord::~tUndoWord() {
#ifdef checkword
		if (m_WordProcess) delete(m_WordProcess);
#endif
	}

	tCursorWord  tUndoWord::Cursor() { return(m_Cursor); }
	tCursorWord  tUndoWord::CursorSelect() { return(m_CursorSelect); }

	void tUndoWord::CursorTop(tCursorWord sCursor) { m_CursorTop = sCursor; }
	tCursorWord  tUndoWord::CursorTop() { return(m_CursorTop); }

	tBool tUndoWord::Do() {
#ifdef checkword
		cout << "Do " << OperationName();
#endif
		return(true);
	}

	tBool tUndoWord::Undo() {
#ifdef checkword
		cout << "Undo " << OperationName();
#endif
		return(true);
	}


	// Undo Redo for insert 
	tUndoWordInsert::tUndoWordInsert(tCursorWord sCursor, tCursorWord sCursorSelect, tCursorWord sCursorTop, t16Char sChar, tWordFormat* sWordFormat) :
		tUndoWord(sCursor, sCursorSelect,sCursorTop), 
		m_Char(sChar), 
		m_CursorAfter(sCursor.WordProcess()), 
		m_WordFormat(sWordFormat),
		m_UndoDelete(nullptr) {
		if (m_WordFormat != nullptr) m_WordFormat->Inc();
#ifdef checkword
		tStringStream wStream;
		t16String wChar = u"" + m_Char;
		wStream << "Word Insert " << Utf16ToUtf8(wChar);
		OperationName(wStream.str());
#endif
	}
	tUndoWordInsert::~tUndoWordInsert() {
		Clear();
	}

	void tUndoWordInsert::Clear() {
		if (m_UndoDelete != nullptr) {
			delete(m_UndoDelete);
			m_UndoDelete = nullptr;
		}
		if (m_WordFormat != nullptr)
			tWordFormats::Instance()->Delete(m_WordFormat);
		m_WordFormat = nullptr;
	}

	t16Char tUndoWordInsert::Char() { return(m_Char); };

	tWordFormat* tUndoWordInsert::WordFormat() { return(m_WordFormat); }

	tBool tUndoWordInsert::Do() {
		tUndoWord::Do();
#ifdef checkword
		m_WordProcess = new tWordProcess(*m_Cursor.WordProcess());
		m_WordProcess->Cursor(m_Cursor);
#endif

		tWordProcess* wWordProcess = m_Cursor.WordProcess();
		wWordProcess->Cursor(m_Cursor);
		wWordProcess->RenderCursorTop(m_CursorTop);

		if (m_CursorSelect.Active()) {
			m_UndoDelete = new tUndoWordDelete(m_Cursor, m_CursorSelect, m_CursorTop, false);
			m_UndoDelete->Do();
		}

		wWordProcess->InsertChar(this);
		m_CursorAfter = wWordProcess->Cursor();
		wWordProcess->RazSelect();

		return(true);
	};

	tBool tUndoWordInsert::Undo() {
		tUndoWord::Undo();
		tWordProcess* wWordProcess = m_Cursor.WordProcess();
		wWordProcess->Cursor(m_CursorAfter);

		tUndoWordDelete wUndoDelete=tUndoWordDelete(m_CursorAfter,m_CursorAfter,m_CursorTop, true);
		wWordProcess->DeleteChar(&wUndoDelete);

		if (m_UndoDelete != nullptr) {
			m_UndoDelete->Undo();
			delete(m_UndoDelete);
			m_UndoDelete = nullptr;
		} else {
			wWordProcess->RazSelect();
		}

		wWordProcess->RenderCursorTop(m_CursorTop);

#ifdef checkword
		wWordProcess->Check();
		assert(*m_WordProcess == *m_Cursor.WordProcess());
		delete(m_WordProcess);
		m_WordProcess = nullptr;
#endif


		return(true);
	};

	// Undo Redo for Delete 
	tUndoWordDelete::tUndoWordDelete(tCursorWord sCursor, tCursorWord sCursorSelect, tCursorWord sCursorTop, tBool sLeft) :
		tUndoWord(sCursor, sCursorSelect,sCursorTop), m_Left(sLeft),m_Char(),m_WordFormat(nullptr), m_CursorAfter(sCursor.WordProcess()){
#ifdef checkword
		tStringStream wStream;
		t16String wChar = u"" + m_Char;
		wStream << "Word Delete " << "Cursor " << sCursor.Debug();
		if (m_CursorSelect.Active()) {
			wStream << " Cursor Select" << sCursorSelect.Debug();
		}
		OperationName(wStream.str());
#endif
	}

	tUndoWordDelete::~tUndoWordDelete() {
		Clear();
	}

	void tUndoWordDelete::Clear() {
		if (m_WordFormat != nullptr)
			tWordFormats::Instance()->Delete(m_WordFormat);
		m_WordFormat = nullptr;
		for (auto wParagraph : m_SaveParagraphVector) {
			delete(wParagraph);
		}
		m_SaveParagraphVector.clear();
	}

	tBool tUndoWordDelete::Left() { return(m_Left); }

	t16Char tUndoWordDelete::Char() { return(m_Char); }
	void tUndoWordDelete::Char(t16Char sChar) { m_Char = sChar; }

	tWordFormat* tUndoWordDelete::WordFormat() { return(m_WordFormat); }

	void tUndoWordDelete::WordFormat(tWordFormat* sFormat) {
		if (m_WordFormat == sFormat) {
			return;
		}
		if (m_WordFormat != nullptr) {
			tWordFormats::Instance()->Delete(m_WordFormat);
		}
		m_WordFormat = sFormat;
		if (m_WordFormat != nullptr) {
			m_WordFormat->Inc();
		}
	}

	tParagraphVector* tUndoWordDelete::ParagraphVector() { return(&m_SaveParagraphVector); }

	void tUndoWordDelete::PushParagraph(tParagraph* sParagraph) {
		m_SaveParagraphVector.push_back(sParagraph);
	}


	tBool tUndoWordDelete::Do() {
		tUndoWord::Do();

		tBool wOk;
#ifdef checkword
		m_WordProcess = new tWordProcess(*m_Cursor.WordProcess());
		m_WordProcess->Cursor(m_Cursor);
#endif
		tWordProcess* wWordProcess = m_Cursor.WordProcess();
		wWordProcess->Cursor(m_Cursor);
		wWordProcess->RenderCursorTop(m_CursorTop);
		if (!m_CursorSelect.Active()) {
			wOk=wWordProcess->DeleteChar(this);
		} else {
			wWordProcess->CursorSelect(m_CursorSelect);
			wOk=wWordProcess->DoDeleteRange(this);
		}
		m_CursorAfter = wWordProcess->Cursor();
		return(wOk);
	};

	tBool tUndoWordDelete::Undo() {
		tUndoWord::Undo();

		tWordProcess* wWordProcess = m_Cursor.WordProcess();
		wWordProcess->Cursor(m_CursorAfter);
		
		if (!m_CursorSelect.Active()) {
			tUndoWordInsert wWordUndoInsert(m_CursorAfter, m_CursorAfter,m_CursorTop, m_Char, m_WordFormat);
			wWordProcess->InsertChar(&wWordUndoInsert);
		} else {
			wWordProcess->UndoDeleteRange(this);
			m_SaveParagraphVector.clear();
		}

		wWordProcess->Cursor(m_Cursor);
		wWordProcess->CursorSelect(m_CursorSelect);
		wWordProcess->RenderCursorTop(m_CursorTop);

#ifdef checkword
		wWordProcess->Check();
		assert(*m_WordProcess == *m_Cursor.WordProcess());
		delete(m_WordProcess);
		m_WordProcess = nullptr;
#endif
		return(true);
	};

	// Character index of a cursor inside its paragraph.
	static tCursorIndex CharOffset(tCursorWord sCursor) {
		tParagraph* wParagraph = sCursor.Paragraph();
		tCursorIndex wOffset = 0;
		if (wParagraph == nullptr) return(0);
		for (tCursorIndex wRun = 0; wRun < sCursor.m_Run; wRun++) {
			tRun* wRunPtr = wParagraph->Run(wRun);
			if (wRunPtr == nullptr) break;
			wOffset += tCursorIndex(wRunPtr->Size());
		}
		return(wOffset + sCursor.m_Char);
	}

	// Cursor on the character at sOffset. The offset is unchanged by a run merge.
	static tCursorWord CursorFromOffset(tWordProcess* sProcess, tCursorIndex sParagraph, tCursorIndex sOffset) {
		tCursorWord wCursor(sProcess, sParagraph, 0, 0);
		tParagraph* wParagraph = sProcess->Paragraph(sParagraph);
		if (wParagraph == nullptr || wParagraph->Size() == 0) return(wCursor);
		tCursorIndex wLeft = sOffset;
		tCursorIndex wLast = tCursorIndex(wParagraph->Size()) - 1;
		for (tCursorIndex wRun = 0; wRun <= wLast; wRun++) {
			tRun* wRunPtr = wParagraph->Run(wRun);
			tCursorIndex wSize = (wRunPtr != nullptr) ? tCursorIndex(wRunPtr->Size()) : 0;
			if ((wLeft < wSize) || (wRun == wLast)) {
				wCursor.m_Run = wRun;
				wCursor.m_Char = wLeft;
				if (wCursor.m_Char >= wSize) wCursor.m_Char = wSize - 1;
				if (wCursor.m_Char < 0) wCursor.m_Char = 0;
				return(wCursor);
			}
			wLeft -= wSize;
		}
		return(wCursor);
	}

	static void MergeParagraph(tWordProcess* sProcess, tCursorIndex sParagraph) {
		if ((sParagraph < 0) || (sParagraph >= tCursorIndex(sProcess->ParagraphCount()))) return;
		tCursorWord wCursor(sProcess, sParagraph, 0, 0);
		tSize wGuard = wCursor.Paragraph()->Size() + 2;
		while (wGuard-- > 0) {
			if (!wCursor.MergeRightRun()) {
				if (!wCursor.RunNext()) break;
			}
		}
	}

	tWordFormat* MapWordFormat(tWordFormat* sBase, tWordFormatAxis sAxis, tString sName, tUnitCss sSize, tInt sWeight, tBool sItalic, tBool sUnderline, tBool sStrike) {
		if (sBase == nullptr) return(nullptr);
		tString wName = sBase->FontName();
		tUnitCss wSize = sBase->FontSize();
		SkColor wColor = sBase->FontColor();
		tFontStyle wStyle = sBase->FontStyle();
		tInt wWeight = sBase->Weight();
		tBool wUnderline = sBase->Underline();
		tBool wStrike = sBase->Strike();
		switch (sAxis) {
		case tWordFormatAxis::Name:
			if (sName != "") wName = sName;
			break;
		case tWordFormatAxis::Size:
			if (!sSize.Empty()) wSize = sSize;
			break;
		case tWordFormatAxis::Weight:
			wWeight = sWeight;
			break;
		case tWordFormatAxis::Italic:
			wStyle = sItalic ? tFontStyle::italic : tFontStyle::normal;
			break;
		case tWordFormatAxis::Underline:
			wUnderline = sUnderline;
			break;
		case tWordFormatAxis::Strike:
			wStrike = sStrike;
			break;
		}
		return(tWordFormats::Instance()->Get(wName, wSize, wColor, wStyle, wWeight, wUnderline, wStrike));
	}

	tUndoWordFormat::tUndoWordFormat(tCursorWord sCursor, tCursorWord sCursorSelect, tCursorWord sCursorTop,
		tWordFormatAxis sAxis, tString sName, tUnitCss sSize, tInt sWeight, tBool sItalic, tBool sUnderline, tBool sStrike) :
		tUndoWord(sCursor, sCursorSelect, sCursorTop),
		m_Axis(sAxis),
		m_Name(sName),
		m_Size(sSize),
		m_Weight(sWeight),
		m_Italic(sItalic),
		m_Underline(sUnderline),
		m_Strike(sStrike),
		m_CaretParagraph(sCursor.m_Paragraph),
		m_CaretOffset(0),
		m_SelectParagraph(sCursorSelect.m_Paragraph),
		m_SelectOffset(0),
		m_FirstParagraph(0),
		m_LastParagraph(0),
		m_Captured(false) {
		OperationName("Word Format");
	}

	tUndoWordFormat::~tUndoWordFormat() {
		for (tPiece& wPiece : m_Pieces) {
			tWordFormats::Instance()->Delete(wPiece.m_Old);
			tWordFormats::Instance()->Delete(wPiece.m_New);
			wPiece.m_Old = nullptr;
			wPiece.m_New = nullptr;
		}
		m_Pieces.clear();
	}

	tWordFormat* tUndoWordFormat::Map(tWordFormat* sBase) {
		return(MapWordFormat(sBase, m_Axis, m_Name, m_Size, m_Weight, m_Italic, m_Underline, m_Strike));
	}

	tBool tUndoWordFormat::Capture() {
		tWordProcess* wProcess = m_Cursor.WordProcess();
		if ((wProcess == nullptr) || !m_Cursor.Active() || !m_CursorSelect.Active()) return(false);
		if (m_Cursor == m_CursorSelect) return(false);

		m_CaretOffset = CharOffset(m_Cursor);
		m_SelectOffset = CharOffset(m_CursorSelect);

		tCursorWord wFirst = m_Cursor;
		tCursorWord wLast = m_CursorSelect;
		if (wLast < wFirst) {
			wFirst = m_CursorSelect;
			wLast = m_Cursor;
		}
		m_FirstParagraph = wFirst.m_Paragraph;
		m_LastParagraph = wLast.m_Paragraph;

		// Cut the runs so the range starts and ends on a run boundary.
		if (wLast.DivideRun()) {
		}
		if (wFirst.DivideRun()) {
			if (wLast.m_Paragraph == wFirst.m_Paragraph) wLast.m_Run++;
		}
		if (wLast == wFirst) wLast.m_Run++;

		tCursorWord wCursor = wFirst;
		while (wCursor < wLast) {
			tRun* wRun = wCursor.Run();
			if ((wRun == nullptr) || (wRun->TypeRun() == tTypeRun::EndOfText)) break;
			tWordFormat* wOld = wRun->WordFormat();
			if (wOld != nullptr) wOld->Inc();
			tWordFormat* wNew = Map(wOld);
			wRun->WordFormat(wNew);
			m_Pieces.push_back(tPiece{ wRun->Size(), wOld, wNew });
			if (!wCursor.RunNext()) {
				if (!wCursor.ParagraphNext()) break;
			}
		}
		m_Captured = true;
		MergeRange();
		RestoreSelection();
		ReleasePaint();
		return(true);
	}

	void tUndoWordFormat::ApplyPieces(tBool sNew) {
		tWordProcess* wProcess = m_Cursor.WordProcess();
		if ((wProcess == nullptr) || m_Pieces.empty()) return;
		// The first piece starts at the lower anchor. Offsets survive the merge.
		tCursorIndex wStartOffset = 0;
		if ((m_CaretParagraph == m_FirstParagraph) && (m_SelectParagraph == m_FirstParagraph)) {
			wStartOffset = (m_CaretOffset < m_SelectOffset) ? m_CaretOffset : m_SelectOffset;
		} else if (m_CaretParagraph == m_FirstParagraph) {
			wStartOffset = m_CaretOffset;
		} else {
			wStartOffset = m_SelectOffset;
		}
		tCursorWord wCursor = CursorFromOffset(wProcess, m_FirstParagraph, wStartOffset);

		for (tPiece& wPiece : m_Pieces) {
			tSize wLeft = wPiece.m_Count;
			while (wLeft > 0) {
				tRun* wRun = wCursor.Run();
				if ((wRun == nullptr) || (wRun->TypeRun() == tTypeRun::EndOfText)) return;
				// The anchor can sit in the middle of a merged run. Keep the prefix.
				if (wCursor.m_Char > 0) {
					if (!wCursor.DivideRun()) return;
					wRun = wCursor.Run();
				}
				if (wRun->Size() > wLeft) {
					wCursor.m_Char = tCursorIndex(wLeft);
					if (!wCursor.DivideRun()) return;
					if (!wCursor.RunPrec()) return;
					wCursor.m_Char = 0;
					wRun = wCursor.Run();
				}
				wRun->WordFormat(sNew ? wPiece.m_New : wPiece.m_Old);
				if (wRun->Size() > wLeft) return;
				wLeft -= wRun->Size();
				if (!wCursor.RunNext()) {
					if (!wCursor.ParagraphNext()) return;
				}
			}
		}
	}

	void tUndoWordFormat::MergeRange() {
		tWordProcess* wProcess = m_Cursor.WordProcess();
		if (wProcess == nullptr) return;
		for (tCursorIndex wParagraph = m_FirstParagraph; wParagraph <= m_LastParagraph; wParagraph++) {
			MergeParagraph(wProcess, wParagraph);
		}
	}

	void tUndoWordFormat::RestoreSelection() {
		tWordProcess* wProcess = m_Cursor.WordProcess();
		if (wProcess == nullptr) return;
		wProcess->Cursor(CursorFromOffset(wProcess, m_CaretParagraph, m_CaretOffset));
		wProcess->CursorSelect(CursorFromOffset(wProcess, m_SelectParagraph, m_SelectOffset));
	}

	void tUndoWordFormat::ReleasePaint() {
		tWordProcess* wProcess = m_Cursor.WordProcess();
		if (wProcess == nullptr) return;
		tWordProcessCallBack* wCallback = wProcess->WordProcessCallBack();
		if (wCallback != nullptr) wCallback->FreeAllParagraphRender();
	}

	tBool tUndoWordFormat::Do() {
		tUndoWord::Do();
#ifdef checkword
		if (m_WordProcess != nullptr) delete(m_WordProcess);
		m_WordProcess = new tWordProcess(*m_Cursor.WordProcess());
		m_WordProcess->Cursor(m_Cursor);
#endif
		tBool wOk;
		if (!m_Captured) {
			wOk = Capture();
		} else {
			ApplyPieces(true);
			MergeRange();
			RestoreSelection();
			ReleasePaint();
			wOk = true;
		}
#ifdef checkword
		if (wOk && (m_Cursor.WordProcess() != nullptr)) m_Cursor.WordProcess()->Check();
#endif
		return(wOk);
	}

	tBool tUndoWordFormat::Undo() {
		tUndoWord::Undo();
		ApplyPieces(false);
		MergeRange();
		RestoreSelection();
		ReleasePaint();
#ifdef checkword
		tWordProcess* wProcess = m_Cursor.WordProcess();
		if (wProcess != nullptr) {
			wProcess->Check();
			if (m_WordProcess != nullptr) {
				assert(*m_WordProcess == *wProcess);
				delete(m_WordProcess);
				m_WordProcess = nullptr;
			}
		}
#endif
		return(true);
	}

	tUndoWordAlign::tUndoWordAlign(tCursorWord sCursor, tCursorWord sCursorSelect, tCursorWord sCursorTop,
		tCursorIndex sFirst, tCursorIndex sLast, tTextAlign sAlign) :
		tUndoWord(sCursor, sCursorSelect, sCursorTop),
		m_Align(sAlign),
		m_First(sFirst),
		m_Last(sLast),
		m_Captured(false) {
		OperationName("Word Align");
	}

	tUndoWordAlign::~tUndoWordAlign() {}

	void tUndoWordAlign::Apply(tBool sNew) {
		tWordProcess* wProcess = m_Cursor.WordProcess();
		if (wProcess == nullptr) return;
		for (tSaved& wSaved : m_Saved) {
			tParagraph* wParagraph = wProcess->Paragraph(wSaved.m_Paragraph);
			if (wParagraph == nullptr) continue;
			wParagraph->TextAlign(sNew ? m_Align : wSaved.m_Old);
		}
	}

	void tUndoWordAlign::ReleasePaint() {
		tWordProcess* wProcess = m_Cursor.WordProcess();
		if (wProcess == nullptr) return;
		for (tSaved& wSaved : m_Saved) {
			if ((wSaved.m_Paragraph >= 0) && (wSaved.m_Paragraph < tCursorIndex(wProcess->ParagraphCount()))) {
				wProcess->ResetParagraph(wSaved.m_Paragraph);
			}
		}
	}

	tBool tUndoWordAlign::Do() {
		tUndoWord::Do();
#ifdef checkword
		if (m_WordProcess != nullptr) delete(m_WordProcess);
		m_WordProcess = new tWordProcess(*m_Cursor.WordProcess());
		m_WordProcess->Cursor(m_Cursor);
#endif
		tWordProcess* wProcess = m_Cursor.WordProcess();
		if (wProcess == nullptr) return(false);
		if (!m_Captured) {
			if (m_First > m_Last) std::swap(m_First, m_Last);
			tBool wChanged = false;
			for (tCursorIndex wIndex = m_First; wIndex <= m_Last; wIndex++) {
				tParagraph* wParagraph = wProcess->Paragraph(wIndex);
				if (wParagraph == nullptr) continue;
				tTextAlign wOld = wParagraph->TextAlign();
				m_Saved.push_back(tSaved{ wIndex, wOld });
				if (wOld != m_Align) wChanged = true;
			}
			m_Captured = true;
			if (!wChanged) return(false);
		}
		Apply(true);
		ReleasePaint();
#ifdef checkword
		wProcess->Check();
#endif
		return(true);
	}

	tBool tUndoWordAlign::Undo() {
		tUndoWord::Undo();
		Apply(false);
		ReleasePaint();
#ifdef checkword
		tWordProcess* wProcess = m_Cursor.WordProcess();
		if (wProcess != nullptr) {
			wProcess->Check();
			if (m_WordProcess != nullptr) {
				assert(*m_WordProcess == *wProcess);
				delete(m_WordProcess);
				m_WordProcess = nullptr;
			}
		}
#endif
		return(true);
	}

	tUndoWordPaste::tUndoWordPaste() : tUndo(), m_Live(true) {
		OperationName("Paste");
	}

	tUndoWordPaste::~tUndoWordPaste() {
		for (tUndo* wStep : m_Steps) {
			delete wStep;
		}
		m_Steps.clear();
	}

	void tUndoWordPaste::Push(tUndo* sStep) {
		if (sStep != nullptr) m_Steps.push_back(sStep);
	}

	tBool tUndoWordPaste::Empty() {
		return m_Steps.empty();
	}

	tBool tUndoWordPaste::Do() {
		// The live paste already ran each insert. Redo is the second pass.
		if (m_Live) {
			m_Live = false;
			return true;
		}
		for (tUndo* wStep : m_Steps) {
			if (!wStep->Do()) return false;
		}
		return true;
	}

	tBool tUndoWordPaste::Undo() {
		for (auto wStep = m_Steps.rbegin(); wStep != m_Steps.rend(); ++wStep) {
			if (!(*wStep)->Undo()) return false;
		}
		return true;
	}

} // end of namespace

#endif