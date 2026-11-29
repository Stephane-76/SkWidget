#include <SkWindow.hpp>
#include "../include/SkWord.hpp"
#include "../include/SkWordUndo.hpp"

namespace SkWord {

	// SkRun ==================================================================
	tRun::tRun() : tClass(), m_String(u""), m_TypeRun(tTypeRun::Word), m_WordFormat(nullptr) {}
	tRun::tRun(tWordFormat* sWordFormat, t16String sString) : tClass(), m_String(sString), m_TypeRun(tTypeRun::Word), m_WordFormat() {
		m_WordFormat = sWordFormat;
		if (m_WordFormat) m_WordFormat->Inc();
		m_String = sString;
#ifdef checkword 
		assert(m_String.length() != 0);
#endif
		if (m_String[0] == kReturn) {
#ifdef checkword 
			assert(m_String.length() == 1);
#endif
			m_TypeRun = tTypeRun::Return;
		}
		if (m_String[0] == kTab) {
#ifdef checkword 
			assert(m_String.length() == 1);
#endif
			m_TypeRun = tTypeRun::Tab;
		}
		if (m_String[0] == kSpace) {
#ifdef checkword 
			assert(m_String.length() == 1);
#endif
			m_TypeRun = tTypeRun::Space;
		}
		if (m_String[0] == kEnd) {
#ifdef checkword 
			assert(m_String.length() == 1);
#endif
			m_TypeRun = tTypeRun::EndOfText;
		}
	}

	tRun::tRun(const tRun& sRun) : tClass(sRun),
		m_String(sRun.m_String),
		m_TypeRun(sRun.m_TypeRun),
		m_WordFormat(sRun.m_WordFormat) {
		if (m_WordFormat) m_WordFormat->Inc();
	}

	tRun::~tRun() {
		Clear();
	}

	void tRun::Clear() {
		if (m_WordFormat) {
			tWordFormats::Instance()->Delete(m_WordFormat);
			m_WordFormat = nullptr;
		}
	}

	tSize tRun::Size() { return(m_String.size()); }

	void tRun::WordFormat(tWordFormat* sWordFormat) {
		if (m_WordFormat == sWordFormat) {
			return;
		}
		// Delete releases the cache entry when this was the last reference.
		if (m_WordFormat != nullptr) {
			tWordFormats::Instance()->Delete(m_WordFormat);
		}
		m_WordFormat = sWordFormat;
		if (m_WordFormat != nullptr) {
			m_WordFormat->Inc();
		}
	}
	tWordFormat* tRun::WordFormat() { return(m_WordFormat); }

	tTypeRun tRun::TypeRun() { return(m_TypeRun); }
	t16String tRun::String() { return(m_String); }
	void  tRun::String(t16String sString) { m_String = sString; };

	bool tRun::operator == (const tRun& sRun) {
		if (m_String != sRun.m_String) return(false);
		if (m_TypeRun !=sRun.m_TypeRun) return(false);
		if (m_WordFormat != sRun.m_WordFormat) return(false);
		return(true);
	}

	bool tRun::operator != (const tRun& sRun) {
		return(!(*this == sRun));
	}

#ifdef debugword
	tString tRun::Debug() {
		tStringStream wStream;
		switch (m_TypeRun) {
		case tTypeRun::Word: wStream << "{" << Utf16ToUtf8(String()) << "}";  break;
		case tTypeRun::Space: wStream << "[s]"; break;
		case tTypeRun::Return: wStream << "[r]"; break;
		case tTypeRun::Tab: wStream << "[t]"; break;
		case tTypeRun::EndOfText: wStream << "[e]"; break;
		case tTypeRun::Bullet: wStream << "[b]"; break;
		}
		return(wStream.str());
	}
#endif


	// SkParagraph ============================================================
	tParagraph::tParagraph() : tClass(), m_TextAlign(tTextAlign::left), m_LineHeight(0, tUnitMetrics::pixels), m_NumParagraph(0) {};

	tParagraph::tParagraph(const tParagraph& sParagraph) : tClass(sParagraph),
		m_TextAlign(sParagraph.m_TextAlign),
		m_LineHeight(sParagraph.m_LineHeight),
		m_NumParagraph(sParagraph.m_NumParagraph) {
		// Copy run vector
		for (auto wRun : sParagraph.m_RunVector) {
			m_RunVector.push_back(new tRun(*wRun));
		}
	}

	tParagraph::~tParagraph() {
		Clear();
	}

	void tParagraph::Clear() {
		for (auto wRun : m_RunVector) {
			delete(wRun);
		}
		m_RunVector.clear();
	}

	tBool tParagraph::IsEmpty() {
		return(m_RunVector.empty());
	}

	tCursorIndex tParagraph::NumParagraph() { return(m_NumParagraph); }
	void tParagraph::NumParagraph(tCursorIndex sNumParagraph) { m_NumParagraph = sNumParagraph; }

	tCursorIndex tParagraph::RunIndex(tRun* sRun) {
		tCursorIndex wIndex= 0;
		for (auto wRun : m_RunVector) {
			if (wRun == sRun) {
				return(wIndex);
			}
			wIndex++;
		}
		assert(false);
		return(-1);
	};

	tSize tParagraph::Size() { return(m_RunVector.size()); }

	tRun* tParagraph::Run(tSize sPos) {
		if ((sPos>=0) && (sPos < m_RunVector.size())) {
			return((m_RunVector[sPos]));
		}
		return(nullptr);
	}

	void tParagraph::PushRun(tRun* sRun) {
		m_RunVector.push_back(sRun);
	}

	// Format Text ========================================================
	tTextAlign tParagraph::TextAlign() { return(m_TextAlign); }
	void tParagraph::TextAlign(tTextAlign sTextAlign) { m_TextAlign = sTextAlign; }
	tUnitCss tParagraph::LineHeight() { return(m_LineHeight); }
	void tParagraph::LineHeight(tUnitCss sLineHeight) { m_LineHeight = sLineHeight; }

	void tParagraph::CopyWithoutRun(tParagraph* sParagraph) {
		m_TextAlign = sParagraph->m_TextAlign;
		m_LineHeight = sParagraph->m_LineHeight;
	}
	bool tParagraph::operator == (const tParagraph& sParagraph) {
		if (m_TextAlign != sParagraph.m_TextAlign) return(false);
		if (m_LineHeight  != sParagraph.m_LineHeight) return(false);

		if (m_RunVector.size()!=sParagraph.m_RunVector.size()) return(false);
		for (tSize wInd = 0; wInd < m_RunVector.size(); wInd++) {
			if (*m_RunVector[wInd] != *sParagraph.m_RunVector[wInd]) {
#ifdef checkword
				tString wString1 = Utf16ToUtf8(m_RunVector[wInd]->String());
				tString wString2 = Utf16ToUtf8(sParagraph.m_RunVector[wInd]->String());

				cout << "Run " << wInd << ":" << wString1 << ":" << wString2 << " Not Equal !" << endl;
#endif
				return(false);
			}
		}
		return(true);
	}
	bool tParagraph::operator != (const tParagraph& sParagraph) {
		return(!(*this == sParagraph));
	}

#ifdef debugword
	tString tParagraph::Debug() {
		tStringStream wStream;
		wStream << "Paragraph :";
		// Loop on Run 
		tCursorIndex wIndex = 0;
		for (auto wRun : m_RunVector) {
			cout << "/";
			wStream << wRun->Debug();
			wStream << ":" << wIndex++;
		}
		wStream << endl;
		return(wStream.str());
	}
#endif


	// Cursor =============================================================
	tCursorWord::tCursorWord(tWordProcess* sWordProcess) : tClass(), 
		m_WordProcess(sWordProcess), 
		m_Paragraph(-1), 
		m_Run(-1), 
		m_Char(-1) {}

	tCursorWord::tCursorWord(tWordProcess* sWordProcess,tCursorIndex sParagraph, tCursorIndex sRun, tCursorIndex sChar) : tClass(),
		m_WordProcess(sWordProcess),
		m_Paragraph(sParagraph),
		m_Run(sRun),
		m_Char(sChar) {}


	tCursorWord::tCursorWord(const tCursorWord& sCursor) : tClass(), 
		m_WordProcess(sCursor.m_WordProcess), 
		m_Paragraph(sCursor.m_Paragraph), m_Run(sCursor.m_Run), m_Char(sCursor.m_Char) {}


	void tCursorWord::WordProcess(tWordProcess* sWordProcess) { m_WordProcess = sWordProcess; }
	tWordProcess* tCursorWord::WordProcess() { return(m_WordProcess); }

	void tCursorWord::Initialize() {
		m_Paragraph = 0;
		m_Run = 0;
		m_Char = 0;
	}

	void tCursorWord::SetInactive() {
		m_Paragraph = -1;
		m_Run = -1;
		m_Char = -1;
	}

	tBool tCursorWord::Active() {
		return(!(
			(m_Paragraph == -1) &&
			(m_Run == -1) &&
			(m_Char == -1)));
	}

	tParagraph* tCursorWord::Paragraph() {
#ifdef checkword
		assert(m_WordProcess->Paragraph(m_Paragraph) != nullptr);
#endif
		return(m_WordProcess->Paragraph(m_Paragraph));
	}
	tRun* tCursorWord::Run() {
#ifdef checkword
		tRun* wRun = m_WordProcess->Run(m_Paragraph, m_Run);
		tParagraph* wParagraph = nullptr;
		if (wRun == nullptr) {
			wParagraph = Paragraph();
		}
		assert(wRun != nullptr);
#endif
		return(m_WordProcess->Run(m_Paragraph,m_Run));
	}
	t16Char* tCursorWord::CharPt() {
		return(m_WordProcess->CharPt(m_Paragraph, m_Run,m_Char));
	}

	void tCursorWord::Char(tCursorIndex sChar) { 
#ifdef checkword
		tRun* wRun = Run();
		assert(sChar<wRun->String().length());
#endif
		m_Char = sChar;
	}

	tCursorIndex tCursorWord::Char() { 
		return(m_Char);
	}

	tSize tCursorWord::Size() { return(Run()->Size());	}


	void tCursorWord::GotoTop() {
		m_Paragraph = 0;
		m_Run = 0;
		m_Char = 0;
	}

	void tCursorWord::GotoEnd() {
		m_Paragraph = tInt(m_WordProcess->ParagraphCount()) - 1;
		m_Run = tInt(Paragraph()->Size()) - 1;
		m_Char =tInt(Run()->Size()) - 1;
	}
	
	void tCursorWord::GotoRunTop() {
		m_Run = 0;
		m_Char = 0;
	}
	void tCursorWord::GotoRunEnd() {
		m_Run = tInt(Paragraph()->Size()) - 1;
		tRun* wRun = Run();
		m_Char = tInt(wRun->Size()) - 1;
	}

	tBool tCursorWord::ParagraphNext() {
		if (m_Paragraph < m_WordProcess->ParagraphCount() - 1) {
			m_Paragraph++;
			m_Run = 0;
			m_Char =0;
			return(true);
		}
		return(false);
	}
	tBool tCursorWord::ParagraphPrec() {
		if (m_Paragraph > 0) {
			m_Paragraph--;
			tParagraph* wParagraph = Paragraph();
			m_Run = tInt(wParagraph->Size()) - 1;
			m_Char = tInt(Run()->Size()) - 1;
			return(true);
		}
		return(false);
	}

	tBool tCursorWord::RunNext() {
		tParagraph* wParagraph = Paragraph();
		if (m_Run < tInt(wParagraph->Size()) -1) {
			m_Run++;
			m_Char = 0;
			return(true);
		}
		return(false);
	}

	tBool tCursorWord::RunPrec() {
		if (m_Run > 0) {
			m_Run--;
#ifdef checkword 
			m_Char = 0;
#endif
			tRun* wRun = Run();
			m_Char = tInt(wRun->Size())-1;
			return(true);
		}
		return(false);
	}

	tBool tCursorWord::Next() {
		tRun* wRun = Run();
		if (m_Char < wRun->Size() -1) {
			m_Char++;
			return(true);
		}
		return(false);
	};

	tBool tCursorWord::Prec() {
		if (m_Char > 0) {
			m_Char--;
			return(true);
		}
		return(false);
	};

	tBool tCursorWord::Right() {
		if (!Next()) {
			if (!RunNext()) {
				return(ParagraphNext());
			}
		}
		return(true);
	}
	tBool tCursorWord::Left() {
		if (!Prec()) {
			if (!RunPrec()) {
				return(ParagraphPrec());
			}
		}
		return(true);
	}

	tBool tCursorWord::RunEquals(const tCursorWord& sCursor) {
		return((m_Paragraph == sCursor.m_Paragraph) &&
			(m_Run == sCursor.m_Run));
	}

	void tCursorWord::ResetParagraph() {
		m_WordProcess->ResetParagraph(m_Paragraph);
	}

	tBool tCursorWord::BeginParagraph() {
		return((m_Run == 0) && (m_Char == 0));
	}

	tBool tCursorWord::EndParagraph() {
		tParagraph* wParagraph = Paragraph();
		tRun* wRun = Run();
		return((m_Run == wParagraph->Size()-1) && (m_Char == wRun->Size()-1));
	}

	tBool tCursorWord::BeginWord() {
		return(m_Char == 0);
	};

	tBool tCursorWord::EndWord() {
		return(m_Char == Run()->Size()-1);
	}
	void tCursorWord::PushRun(tRun* sRun) {
		tParagraph* wParagraph = Paragraph();
#ifdef checkword
		assert(sRun->String() != u"");
#endif
		wParagraph->PushRun(sRun);
	}

	void tCursorWord::InsertRun(tRun* sRun) {
		tParagraph* wParagraph = Paragraph();
		assert(sRun->String() != u"");
		tRunVector::const_iterator wIterator = wParagraph->m_RunVector.begin() + m_Run;
		wParagraph->m_RunVector.insert(wIterator, sRun);
	}

	void tCursorWord::DeleteRun() {
		tRun* wRun = Run();
		tParagraph* wParagraph = Paragraph();
		assert(wParagraph != nullptr);
		tRunVector::const_iterator wIterator = wParagraph->m_RunVector.begin() + m_Run;
		wParagraph->m_RunVector.erase(wIterator);
		//if (m_Run >= wParagraph->m_RunVector.size()) m_Run = wParagraph->m_RunVector.size() - 1;
		delete(wRun);
	};

	tBool tCursorWord::MergeLeftRun() {
#ifdef debugword
		cout << "Before SkCursorWord::MergeLeftRun() ->";
		cout << Debug();
#endif
		if (m_Run > 0) {
			tCursorWord wCursor(*this);
			tRun* wRunRight = Run();
			wCursor.m_Run--;
			tRun* wRunLeft = wCursor.Run();

			if ((wRunLeft->m_TypeRun == tTypeRun::Word) && (wRunRight->m_TypeRun == tTypeRun::Word)) {
				if (wRunLeft->WordFormat() == wRunRight->WordFormat()) {
					tCursorIndex wSize = tInt(wRunLeft->String().size());
					t16String wString = wRunLeft->String() + wRunRight->String();
					wRunLeft->String(wString);
					DeleteRun();
					m_Run--;
					m_Char = wSize;
#ifdef debugword
					cout << "Ok ->";
					cout << Debug();
					tString wString8 = Utf16ToUtf8(wString);
					cout << "Mergeleft :" << wString8 << endl;
#endif
					return(true);
				}
			}

		}
#ifdef debugword
		cout << "Not Ok ->";
		cout << Debug();
#endif
		return(false);
	}

	tBool tCursorWord::MergeRightRun() {
#ifdef debugword
		cout << "Before SkCursorWord::MergeRightRun() ->";
		cout << Debug();
#endif
		tParagraph* wParagraph = Paragraph();
		if (wParagraph->m_RunVector.size() > 1) {
			if (m_Run < wParagraph->m_RunVector.size() - 2) {
				tCursorWord wCursor(*this);
				wCursor.m_Char = 0;
				tRun* wRun = wCursor.Run();
				wCursor.m_Run++;
				tRun* wRunRight = wCursor.Run();

				if ((wRun->m_TypeRun == tTypeRun::Word) && (wRunRight->m_TypeRun == tTypeRun::Word)) {
					if (wRun->WordFormat() == wRunRight->WordFormat()) {
						tCursorIndex wSize = tInt(wRun->String().size());
						t16String wString = wRun->String() + wRunRight->String();
						wRunRight->String(wString);
						DeleteRun();
						m_Char = wSize;
#ifdef debugword
						cout << "Ok ->";
						cout << Debug();
						tString wString8 = Utf16ToUtf8(wString);
						cout << "MergeRight :" << wString8 << endl;
#endif

						return(true);
					}
				}

			}
		}
#ifdef debugword
		cout << "Not Ok ->";
		cout << Debug();
#endif
		return(false);
	}


	tBool tCursorWord::DivideRun() {
#ifdef debugword
			cout << "Before SkCursorWord::DivideRun() ->";
			cout << Debug();
#endif

		tParagraph* wParagraph = Paragraph();
		if (!BeginWord()) {
			tRun* wRun = Run();
			tRunVector::const_iterator wIterator = wParagraph->m_RunVector.begin() + (m_Run + 1);
			tRun* wNewRun = new tRun(*wRun);
			wParagraph->m_RunVector.insert(wIterator, wNewRun);
			t16String wString = wRun->String();
			t16String wLeftString = wString.substr(0, m_Char);
			t16String wRightString = wString.substr(m_Char, wString.length());
#ifdef checkword
			assert(wLeftString != u"");
			assert(wRightString != u"");
#endif // checkword
			wRun->String(wLeftString);
			m_Run++;
			m_Char = 0;
			wRun = Run();
			wRun->String(wRightString);
#ifdef debugword
			cout << "Ok ->";
			cout << Debug();
#endif
		return(true);
		}
#ifdef debugword
		cout << "Not Ok ->";
		cout << Debug();
#endif

		return(false);
	}

	void tCursorWord::InsertParagraph() {
		tParagraph* wNewParagraph = new tParagraph();

		// Insert paragraph 
		tParagraphVector::const_iterator wIterator = m_WordProcess->m_ParagraphVector.begin() + (m_Paragraph);
		m_WordProcess->m_ParagraphVector.insert(wIterator, wNewParagraph);
		m_WordProcess->RenumParagraph(m_Paragraph);
	}

	void tCursorWord::DeleteParagraph() {
		tParagraphVector::iterator wIterator = m_WordProcess->m_ParagraphVector.begin() + m_Paragraph;
		tParagraph* wParagraph = *wIterator;

		// Rendering (Reset Paragraph)
		m_WordProcess->ResetParagraph(m_Paragraph);


		m_WordProcess->m_ParagraphVector.erase(wIterator);

		delete(wParagraph);
		m_WordProcess->RenumParagraph(m_Paragraph-1);
	}

	void tCursorWord::MergeParagraph() {
		tCursorWord wCursor(*this);
		tCursorWord wCursorMerge(*this);
		wCursor.m_Paragraph++;
		if (wCursor.m_Paragraph < m_WordProcess->ParagraphCount()) {
			tParagraph* wParagraphNext = wCursor.Paragraph();
			// Is Merge Run 
			for (auto wRun : wParagraphNext->m_RunVector) {
				PushRun(wRun);
			}
			wParagraphNext->m_RunVector.clear();
			wCursor.DeleteParagraph();
			// if last paragraph change cursor
			if (m_Paragraph >= m_WordProcess->m_ParagraphVector.size()) {
				m_Paragraph = tInt(m_WordProcess->m_ParagraphVector.size()) - 1;
			}
			MergeRightRun();
		}
	}

	void tCursorWord::DivideParagraph() {
		// Divide Paragraph ===================================================
		tParagraph* wParagraph = Paragraph();
		tParagraph* wNewParagraph = new tParagraph();
		wNewParagraph->CopyWithoutRun(wParagraph);

		// Insert Paragraph ===================================================
		// Is Begin ===========================================================
		if (BeginParagraph()) {
			// Insert paragraph 
			tParagraphVector::const_iterator wIterator = m_WordProcess->m_ParagraphVector.begin() + (m_Paragraph);
			m_WordProcess->m_ParagraphVector.insert(wIterator, wNewParagraph);
			m_WordProcess->RenumParagraph(m_Paragraph);

			// Set Cursor on begin paragraph
			m_Run = 0;
			m_Char = 0;

		} else {
			// Is Middle or end ===================================================
			DivideRun();
			// Cursor on left run pos 0
			m_Run--;
			m_Char = 0;

			// Insert paragraph after divide 
			tParagraphVector::const_iterator wIterator = m_WordProcess->m_ParagraphVector.begin() + (m_Paragraph + 1);
			m_WordProcess->m_ParagraphVector.insert(wIterator, wNewParagraph);
			m_WordProcess->RenumParagraph(m_Paragraph +1);
			// Reset Rendering of first paragraph
			m_WordProcess->ResetParagraph(m_Paragraph);

			// Move Run beetween 2 paragraph
			tParagraph* wParagraph = Paragraph();
			tCursorIndex wCursor = m_Run + 1;
			// Place Run on the new Paragraph
			if (wCursor < wParagraph->m_RunVector.size()) {
				while (wCursor < wParagraph->m_RunVector.size()) {
					wNewParagraph->m_RunVector.push_back(wParagraph->m_RunVector[wCursor]);
					wCursor++;
				}
				// Raz moved run on the vector paragraph
				tRunVector::iterator wIteratorBegin = wParagraph->m_RunVector.begin() + (m_Run + 1);
				wParagraph->m_RunVector.erase(wIteratorBegin, wParagraph->m_RunVector.end());
			}
			// Place of last run in paragraph (Don't change sCursorWord.m_Char)
			m_Run = tInt(wParagraph->Size()) - 1;
		}
	}


#ifdef debugword
	tString tCursorWord::Debug() {
		tStringStream wStream;
		wStream << "Cursor {" << m_Paragraph << "," << m_Run << ", " << m_Char << " }";
		wStream << "Format " << Run()->WordFormat()->FontName() << ":" << Run()->WordFormat()->FontSize() << endl;
		wStream << Run()->Debug();
		wStream << endl;
		return(wStream.str());
	}
#endif


	bool tCursorWord::operator < (const tCursorWord& sCursor) {
		if (m_Paragraph < sCursor.m_Paragraph) { return(true); }
		if (m_Paragraph== sCursor.m_Paragraph) {
			if (m_Run < sCursor.m_Run) { return(true); }
			if (m_Run == sCursor.m_Run) {
					return(m_Char < sCursor.m_Char);
			}
		}
		return(false);

	}
	bool tCursorWord::operator > (const tCursorWord& sCursor) {
		if (m_Paragraph > sCursor.m_Paragraph) { return(true); }
		if (m_Paragraph == sCursor.m_Paragraph) {
			if (m_Run > sCursor.m_Run) { return(true); }
			if (m_Run == sCursor.m_Run) {
				return(m_Char > sCursor.m_Char);
			}
		}
		return(false);
	}
	bool tCursorWord::operator <= (const tCursorWord& sCursor) {
		if (m_Paragraph < sCursor.m_Paragraph) { return(true); }
		if (m_Paragraph == sCursor.m_Paragraph) {
			if (m_Run < sCursor.m_Run) { return(true); }
			if (m_Run == sCursor.m_Run) {
				return(m_Char <= sCursor.m_Char);
			}
		}
		return(false);
	}
	bool tCursorWord::operator >= (const tCursorWord& sCursor) {
		if (m_Paragraph > sCursor.m_Paragraph) { return(true); }
		if (m_Paragraph == sCursor.m_Paragraph) {
			if (m_Run > sCursor.m_Run) { return(true); }
			if (m_Run == sCursor.m_Run) {
				return(m_Char >= sCursor.m_Char);
			}
		}
		return(false);

	}
	bool tCursorWord::operator == (const tCursorWord& sCursor)  {
		return((m_Paragraph == sCursor.m_Paragraph) &&
			(m_Run == sCursor.m_Run) &&
			(m_Char == sCursor.m_Char));
	}

	bool tCursorWord::operator != (const tCursorWord& sCursor) {
		return(!(*this==sCursor));
	}

	const tCursorWord& tCursorWord::operator = (const tCursorWord& sCursor) {
		m_WordProcess = sCursor.m_WordProcess;
		m_Paragraph = sCursor.m_Paragraph;
		m_Run = sCursor.m_Run;
		m_Char = sCursor.m_Char;
		return(*this);
	}

	// CallBack for reset call back in rendering system =======================
	tWordProcessCallBack::tWordProcessCallBack() : tVirtualClass() {}
	void tWordProcessCallBack::FreeAllParagraphRender() {}
	void tWordProcessCallBack::FreeParagraphRender(tParagraph* sParagraph) {}
		
	void tWordProcessCallBack::CursorTop(tCursorWord sCursor) {}
	void tWordProcessCallBack::Cursor(tCursorWord sCursor) {}
	void tWordProcessCallBack::CursorSelect(tCursorWord sCursor) {}

#ifdef checkword
	void tWordProcessCallBack::Check() {};
#endif

	// SkWordProcess ==========================================================
	tWordProcess::tWordProcess() : tClass(),
		m_Cursor(this),
		m_CursorSelect(this),
		m_CurrentParagraph(nullptr),
		m_DefaultFormat(nullptr),
		m_CallBack(nullptr) {
		m_Cursor.Initialize();
		m_CursorSelect.SetInactive();
	}
	
	tWordProcess::tWordProcess(const tWordProcess& sWordProcess) : tClass(sWordProcess),
		m_Cursor(sWordProcess.m_Cursor),
		m_CursorSelect(sWordProcess.m_CursorSelect),
		m_ParagraphVector(),
		m_CurrentParagraph(sWordProcess.m_CurrentParagraph),
		m_DefaultFormat(sWordProcess.m_DefaultFormat),
		m_CallBack(nullptr) {
		if (m_DefaultFormat!=nullptr) m_DefaultFormat->Inc();
		for (auto wParagraph : sWordProcess.m_ParagraphVector) {
			m_ParagraphVector.push_back(new tParagraph(*wParagraph));
		}
	}

	tWordProcess::~tWordProcess() {
		for (auto wParagraph : m_ParagraphVector) {
			delete(wParagraph);
		}
		m_ParagraphVector.clear();
		if (m_DefaultFormat != nullptr) {
			tWordFormats::Instance()->Delete(m_DefaultFormat);
		}
		if (m_CallBack != nullptr) delete(m_CallBack);
	}

	void tWordProcess::Cursor(tCursorWord sCursor) { m_Cursor = sCursor; }
	tCursorWord tWordProcess::Cursor() { return(m_Cursor); }

	void tWordProcess::CursorSelect(tCursorWord sCursor) { m_CursorSelect = sCursor; }
	tCursorWord tWordProcess::CursorSelect() { return(m_CursorSelect); }

	void tWordProcess::RazSelect() { m_CursorSelect.SetInactive(); }

	tWordFormat* tWordProcess::DefaultFormat() { return(m_DefaultFormat); };
	void tWordProcess::DefaultFormat(tWordFormat* sDefautlFormat) {
		if (m_DefaultFormat == sDefautlFormat) {
			return;
		}
		if (m_DefaultFormat != nullptr) {
			tWordFormats::Instance()->Delete(m_DefaultFormat);
		}
		m_DefaultFormat = sDefautlFormat;
		if (m_DefaultFormat != nullptr) {
			m_DefaultFormat->Inc();
		}
	}

	tWordProcessCallBack* tWordProcess::WordProcessCallBack() { return(m_CallBack); };
	void tWordProcess::WordProcessCallBack(tWordProcessCallBack* sWordProcessCallBack) { m_CallBack = sWordProcessCallBack; }
		
	void tWordProcess::ResetParagraph(tCursorIndex sNumParagraph) {
		assert(sNumParagraph < m_ParagraphVector.size());
		if (m_CallBack != nullptr) {
			tParagraph* wParagraph = m_ParagraphVector[sNumParagraph];
			m_CallBack->FreeParagraphRender(wParagraph);
		}
	};

	void tWordProcess::RenderCursorTop(tCursorWord& sCursor) {
		if (m_CallBack != nullptr) {
			m_CallBack->CursorTop(sCursor);
		}
	}

	void tWordProcess::RenumParagraph(tCursorIndex sNumParagraph) {
		assert(sNumParagraph < m_ParagraphVector.size());
		for (tCursorIndex wNumParagraph = sNumParagraph; wNumParagraph < m_ParagraphVector.size(); wNumParagraph++) {
			m_ParagraphVector[wNumParagraph]->NumParagraph(wNumParagraph);
		}
	};

	tSize tWordProcess::ParagraphCount() { return(m_ParagraphVector.size()); }

	void tWordProcess::ReplaceParagraphs(tParagraphVector& sParagraphs) {
		if (m_CallBack != nullptr) {
			m_CallBack->FreeAllParagraphRender();
		}
		for (auto wParagraph : m_ParagraphVector) {
			delete wParagraph;
		}
		m_ParagraphVector.clear();
		if (sParagraphs.empty()) {
			m_ParagraphVector.push_back(new tParagraph());
		} else {
			m_ParagraphVector = sParagraphs;
		}
		sParagraphs.clear();
		RenumParagraph(0);
		m_CurrentParagraph = m_ParagraphVector.back();
		m_Cursor.Initialize();
		m_CursorSelect.SetInactive();
		if (m_CallBack != nullptr) {
			m_CallBack->Cursor(m_Cursor);
			m_CallBack->CursorSelect(m_CursorSelect);
			m_CallBack->CursorTop(m_Cursor);
		}
	}

	void tWordProcess::EnsureDocument() {
		if (m_ParagraphVector.empty()) {
			m_ParagraphVector.push_back(new tParagraph());
			m_CurrentParagraph = m_ParagraphVector.back();
			m_CurrentParagraph->NumParagraph(0);
			m_Cursor.Initialize();
		}
		PushEndOfText();
	}

	void tWordProcess::PushEndOfText() {
		if (m_ParagraphVector.size() > 0) {
			tParagraph* wLastParagraph = m_ParagraphVector.back();
			// if empty delete
			if (wLastParagraph->Size() > 0) {
				tRun* wRun = wLastParagraph->m_RunVector.back();
				if (wRun->TypeRun() != tTypeRun::EndOfText) {
					wLastParagraph->PushRun(new tRun(m_DefaultFormat, t16String(1, kEnd)));
				}
			} else {
				wLastParagraph->PushRun(new tRun(m_DefaultFormat, t16String(1, kEnd)));
			}
		}
	}

	tParagraph* tWordProcess::Paragraph(tCursorIndex sParagraph) {
		if ((sParagraph < m_ParagraphVector.size()) && (sParagraph >= 0)) {
			return(m_ParagraphVector[sParagraph]);
		}
#ifdef checkword
		assert(false);
#endif
		return(nullptr);
	}

	tRun* tWordProcess::Run(tCursorIndex sParagraph, tCursorIndex sRun) {
		tParagraph* wParagraph = Paragraph(sParagraph);
		if (wParagraph != nullptr) {
			return(wParagraph->Run(sRun));
		}
		return(nullptr);
	}

	t16Char* tWordProcess::CharPt(tCursorIndex sParagraph, tCursorIndex sRun, tCursorIndex sChar) {
		tRun* wRun = Run(sParagraph, sRun);
		if (wRun != nullptr) {
			if ((sChar < wRun->m_String.size()) && (sChar >= 0)) {
				return(&wRun->m_String[sChar]);
			}
		}
		return(nullptr);
	}

	void tWordProcess::Text(tWordFormat* sWordFormat, t16String sText) {
		// A setter replaces the document. The old paragraphs must not stay behind the new text.
		// The render is dropped after the new paragraphs exist. CursorTop needs a laid-out
		// line and asserts while the editor is still being read from XML.
		for (auto wParagraph : m_ParagraphVector) {
			delete wParagraph;
		}
		m_ParagraphVector.clear();
		m_ParagraphVector.push_back(new tParagraph());
		m_CurrentParagraph = m_ParagraphVector.back();
		m_CurrentParagraph->NumParagraph(0);
		t16String wCurrentText = u"";
		for (auto wChar : sText) {
			if ((wChar == kReturn) || (wChar == kTab) || (wChar == kSpace) || wChar == kEnd) {
				if (wCurrentText != u"") m_CurrentParagraph->PushRun(new tRun(sWordFormat, wCurrentText));
				wCurrentText = u"";
				m_CurrentParagraph->PushRun(new tRun(sWordFormat,t16String(1, wChar)));
				if (wChar == kReturn) {
					m_ParagraphVector.push_back(new tParagraph());
					m_CurrentParagraph = m_ParagraphVector.back();
                    m_CurrentParagraph->NumParagraph(tInt(m_ParagraphVector.size()) - 1);
				}
			}
			else {
				wCurrentText += wChar;
			}
		}
		if (wCurrentText != u"") {
			m_CurrentParagraph->PushRun(new tRun(sWordFormat,wCurrentText));
		}
		m_Cursor.Initialize();
		m_CursorSelect.SetInactive();
		if (m_CallBack != nullptr) {
			m_CallBack->FreeAllParagraphRender();
		}
	}

	t16String tWordProcess::Text() {
		t16String wResult = u"";
		for (auto wParagraph : m_ParagraphVector) {
			for (auto wRun : wParagraph->m_RunVector) {
				switch (wRun->m_TypeRun) {
				case tTypeRun::Word: wResult+=wRun->m_String; break;
				case tTypeRun::Return: wResult += kReturn; break;
				case tTypeRun::Tab:wResult += kTab; break;
				case tTypeRun::Space: wResult += kSpace; break;
				case tTypeRun::Bullet:
				case tTypeRun::EndOfText:
					break;
                default: break;
				}
			}
		}
		return(wResult);
	};

	t16String tWordProcess::Text(tCursorWord sBegin, tCursorWord sEnd) {
		t16String wResult = u"";
		if (!sBegin.Active() || !sEnd.Active()) return(wResult);
		if (sEnd < sBegin) std::swap(sBegin, sEnd);
		tCursorWord wCursor(sBegin);
		// One character per step, Right() crosses runs and paragraphs.
		while (wCursor < sEnd) {
			tRun* wRun = wCursor.Run();
			if (wRun == nullptr) break;
			switch (wRun->m_TypeRun) {
			case tTypeRun::Word:
				if (wCursor.m_Char < tCursorIndex(wRun->m_String.length())) {
					wResult += wRun->m_String[wCursor.m_Char];
				}
				break;
			case tTypeRun::Return: wResult += kReturn; break;
			case tTypeRun::Tab: wResult += kTab; break;
			case tTypeRun::Space: wResult += kSpace; break;
			default: break;
			}
			if (!wCursor.Right()) break;
		}
		return(wResult);
	}

	tBool tWordProcess::InsertChar(tUndoWordInsert* sUndo) {
		EnsureDocument();
		tRun* wRun = m_Cursor.Run();
		if (wRun == nullptr) {
			return(false);
		}
		t16Char wChar = sUndo->Char();

		// Take format on undo (for undo DeleteChar)
		tWordFormat* wWordFormat=sUndo->WordFormat();
		if (wWordFormat==nullptr) wWordFormat = wRun->m_WordFormat;
		
		// Return==============================================================
		if (wChar == kReturn) {
			// Divide paragraph 
			m_Cursor.DivideParagraph();
			// Insert run at end of paragraph =================================
			m_Cursor.PushRun(new tRun(wWordFormat, t16String(1, wChar)));
			// Set cursor to the beginning of the next paragraph 
			m_Cursor.m_Paragraph++;
			m_Cursor.m_Run=0;
		} else // Space tab ===================================================
		if ((wChar == kSpace) || (wChar == kTab) ) {
			m_Cursor.DivideRun();
			// Insert new run =================================================
			m_Cursor.InsertRun(new tRun(wWordFormat, t16String(1, wChar)));
			m_Cursor.Right();
		} else {
			// Other characters ===============================================
			//! Particular case verify if end of word =========================
			//! See reciprocs delete with m_Cursor.Right
			// The caret already stepped onto the next run. The character still
			// belongs at the end of the previous word when the face matches.
			if ((wRun->TypeRun() == tTypeRun::Word) && m_Cursor.BeginWord()) {
				tCursorWord wCursor = m_Cursor;
				if (wCursor.RunPrec()) {
					tRun* wRunPrec = wCursor.Run();
					if ((wRunPrec->TypeRun() == tTypeRun::Word) && (wRunPrec->WordFormat()==wWordFormat)) {
						m_Cursor.RunPrec();
						wRun = m_Cursor.Run();
						t16String wString = wRun->String();
						wString += wChar;
						// Size() must see the new character. Otherwise the caret
						// stays on the previous letter and the next insert lands
						// before it ("pane " becomes "pne a").
						wRun->String(wString);
						m_Cursor.Char(tInt(m_Cursor.Size()-1));
						m_Cursor.Right();
						// The line cache still holds the old glyphs until this paragraph is dropped.
						m_Cursor.ResetParagraph();
						return(true);
					}
				}
			}
			if ((wRun->TypeRun() != tTypeRun::Word)) {
				if (wWordFormat != wRun->WordFormat()) {
					m_Cursor.DivideRun();
					// goto right
					m_Cursor.Right();
				}

				m_Cursor.InsertRun(new tRun(wWordFormat, t16String(1, wChar)));
				m_Cursor.MergeRightRun();
				m_Cursor.MergeLeftRun();

			} else {
				// In Word ====================================================
				// Is the same format Insert
				if (wRun->WordFormat() == wWordFormat) {
					t16String wString = wRun->String();
					wString.insert(m_Cursor.Char(), t16String(1, wChar));
					wRun->String(wString);
				} else {
				// is Nor the ame format insert new run =======================
					if (m_Cursor.DivideRun()) {
					}
					// Insert new run =========================================
					m_Cursor.InsertRun(new tRun(wWordFormat, t16String(1, wChar)));
					m_Cursor.MergeRightRun();
				}
			}
			// goto right
			m_Cursor.Right();
		}
#ifdef checkword
		Check();
#endif // checkword
		m_Cursor.ResetParagraph();
		return(true);
	}


	tBool tWordProcess::DeleteChar(tUndoWordDelete* sUndo) {
		if (sUndo->Left()) {
			if (!m_Cursor.Left()) return(false);
		}
		m_Cursor.ResetParagraph();

		tRun* wRun = m_Cursor.Run();
		tTypeRun wTypeRun = wRun->TypeRun();
		switch (wTypeRun) {
		case tTypeRun::Word: {  // Word =======================================
			// Save Format
			sUndo->WordFormat(wRun->WordFormat());
			// Save Char
			t16String wString = wRun->String();
			sUndo->Char(wString[m_Cursor.Char()]);
			wString.erase(m_Cursor.Char(), 1);
			if (wString == u"") {
				m_Cursor.DeleteRun();
				m_Cursor.MergeLeftRun();
			}
			else {
				wRun->String(wString);
				//! Particular case verify if end of word =========================
				//! If end of Word goto right
				//! See reciprocs insert with end of word
				if (m_Cursor.m_Char >= wString.length()) {
					m_Cursor.m_Char = tInt(wString.length()) - 1;
					m_Cursor.Right();
				}
			}
			break;
		}
		case tTypeRun::Return: // Return, Tab, Space ==========================
		case tTypeRun::Tab:
		case tTypeRun::Space: {
			sUndo->WordFormat(wRun->WordFormat());
			t16String wString = wRun->String();
#ifdef checkword
			assert(wRun->String().length() == 1);
			assert(m_Cursor.Char() == 0);
#endif // checkword

			sUndo->Char(wString[m_Cursor.Char()]);
			// delete run 
			m_Cursor.DeleteRun();

			if (wTypeRun == tTypeRun::Return) {
				// Merge paragraph and Run
				m_Cursor.MergeParagraph();
				m_Cursor.MergeLeftRun();
			} else {
				m_Cursor.MergeLeftRun();
			}
			m_Cursor.MergeRightRun();
			break;
		}
		case tTypeRun::Bullet: break;
		case tTypeRun::EndOfText: {
			return(false);
			break;
		}
		}
#ifdef checkword
		Check();
#endif // checkword
		m_Cursor.ResetParagraph();

		// Reset Cursor Top ===================================================
		tCursorWord wCursorTop = sUndo->CursorTop();
		tBool wIsCursorTop = (m_Cursor.m_Paragraph <= wCursorTop.m_Paragraph);
		if (wIsCursorTop) {
			wCursorTop = m_Cursor;
			if (m_CallBack != nullptr) {
				m_CallBack->CursorTop(wCursorTop);
			}
		}
		return(true);
	};
	
	tBool tWordProcess::DoDeleteRange(tUndoWordDelete* sUndo) {
		tCursorWord wFirstCursor = m_Cursor;
		tCursorWord wLastCursor = m_CursorSelect;
		if (m_Cursor > m_CursorSelect) {
			wFirstCursor = m_CursorSelect;
			wLastCursor = m_Cursor;
		}
		
		// Cut Last cursor (Prem) 
		if (wLastCursor.DivideRun()) {
		}

		if (wFirstCursor.DivideRun()) {
			// A run was inserted before the last cursor: keep it on its run.
			if (wLastCursor.m_Paragraph == wFirstCursor.m_Paragraph) {
				wLastCursor.m_Run++;
			}
		}
		// If Same Cursor Delete Central Run
		if (wLastCursor == wFirstCursor) {
			wLastCursor.m_Run++;
		}
		
	
		m_Cursor = wFirstCursor;
		tBool wLeftOk=m_Cursor.Left();

		tCursorIndex wFirstParagraphNum=wFirstCursor.m_Paragraph;
		tCursorIndex wLastParagraphNum=wLastCursor.m_Paragraph;

		tCursorIndex wFirstRunNum=wFirstCursor.m_Run;
		tCursorIndex wLastRunNum=wLastCursor.m_Run;

		tCursorWord wCursor = m_Cursor;

		// Modify cursor Top
		tCursorWord wCursorTop = sUndo->CursorTop();

		// 1 Save 
		for (tCursorIndex wIndP = wFirstParagraphNum; wIndP <= wLastParagraphNum; wIndP++) {
			tParagraph* wParagraph = Paragraph(wIndP);
			tParagraph* wParagraphSave = new tParagraph();

			tCursorIndex wFirstRun = 0;
			tCursorIndex wLastRun = tInt(wParagraph->Size());
			if (wIndP == wFirstParagraphNum) wFirstRun = wFirstRunNum;
			if (wIndP == wLastParagraphNum) wLastRun = wLastRunNum;
			
			for(tCursorIndex wIndR = wFirstRun; wIndR < wLastRun; wIndR++) {
				wParagraphSave->PushRun(wParagraph->Run(wIndR));
			}
			sUndo->PushParagraph(wParagraphSave);
		}
		// 2 erase Run
		for (tCursorIndex wIndP = wFirstParagraphNum; wIndP <= wLastParagraphNum; wIndP++) {
			ResetParagraph(wIndP);			
			tParagraph* wParagraph = Paragraph(wIndP);
						

			tCursorIndex wFirstRun = 0;
			tCursorIndex wLastRun = tInt(wParagraph->Size());
			if (wIndP == wFirstParagraphNum) wFirstRun = wFirstRunNum;
			if (wIndP == wLastParagraphNum) wLastRun = wLastRunNum;

			wParagraph->m_RunVector.erase(wParagraph->m_RunVector.begin()+ wFirstRun, wParagraph->m_RunVector.begin()+ (wLastRun));
		}

		if ((wCursorTop.m_Paragraph >= wFirstParagraphNum) && (wCursorTop.m_Paragraph <= wLastParagraphNum)) {
			wCursorTop.m_Paragraph = wFirstParagraphNum;
			wCursorTop.m_Run = 0;
			wCursorTop.m_Char = 0;
		}

		// 3 Delete paragraph. The last one of the range stays, even when it is empty.
		const tCursorIndex wRangeEnd = wLastParagraphNum;
		tCursorIndex wRemoved = 0;
		tCursorIndex wIndP = wFirstParagraphNum;
		while(wIndP<wLastParagraphNum) {
			tParagraph* wParagraph = Paragraph(wIndP);
			if ((wParagraph != nullptr) && wParagraph->IsEmpty()) {
				m_ParagraphVector.erase(m_ParagraphVector.begin() + wIndP);
				delete(wParagraph);
				wLastParagraphNum--;
				wRemoved++;
			} else {
				wIndP++;
			}
		}
		// The view was below the cut: the paragraphs under it moved up.
		if (wCursorTop.m_Paragraph > wRangeEnd) {
			wCursorTop.m_Paragraph -= wRemoved;
		}
		if (wCursorTop.m_Paragraph >= tCursorIndex(ParagraphCount())) {
			wCursorTop.m_Paragraph = tCursorIndex(ParagraphCount()) - 1;
			if (wCursorTop.m_Paragraph < 0) {
				wCursorTop.m_Paragraph = 0;
			}
			wCursorTop.m_Run = 0;
			wCursorTop.m_Char = 0;
		}

		// 4 renum paragraph
		if (wFirstParagraphNum < tCursorIndex(ParagraphCount())) {
			RenumParagraph(wFirstParagraphNum);
		}

		// if First Paragraph has not return. A cut of every run leaves it empty:
		// there is no last run to read.
		tParagraph* wParagraph = Paragraph(wFirstParagraphNum);
		tRun* wClosing = nullptr;
		if ((wParagraph != nullptr) && (wParagraph->Size() > 0)) {
			wClosing = wParagraph->Run(wParagraph->Size() - 1);
		}
		if ((wClosing == nullptr) && (wParagraph != nullptr) && (wFirstParagraphNum + 1 < tCursorIndex(ParagraphCount()))) {
			tCursorWord wCursorEnd = wFirstCursor;
			wCursorEnd.m_Paragraph = wFirstParagraphNum;
			wCursorEnd.m_Run = 0;
			wCursorEnd.m_Char = 0;
			wCursorEnd.MergeParagraph();
		} else if ((wClosing != nullptr) && (wClosing->TypeRun() != tTypeRun::Return)) {
			// Merge Paragraph
			tCursorWord wCursorEnd = wFirstCursor;
			wCursorEnd.GotoRunEnd();
			wCursorEnd.MergeParagraph();
			wCursorEnd.MergeLeftRun();
		}
		// The cursor can still name a run the cut removed.
		tParagraph* wHere = wFirstCursor.Paragraph();
		if (wHere != nullptr) {
			if ((wHere->Size() == 0) || (wFirstCursor.m_Run < 0) || (wFirstCursor.m_Run >= tCursorIndex(wHere->Size()))) {
				wFirstCursor.m_Run = 0;
				wFirstCursor.m_Char = 0;
			}
			// Merge Left and right (When is posible)
			wFirstCursor.MergeLeftRun();
			wFirstCursor.MergeRightRun();
		}

		// Inactive Cursor Select
		m_CursorSelect.SetInactive();
		
		if (wLeftOk) m_Cursor.Right();
		if (m_CallBack != nullptr) {
			// Erase all render paragraph
			m_CallBack->FreeAllParagraphRender();
			// Set Cursor
			m_CallBack->Cursor(m_Cursor);
			// Set Cursor Top
			m_CallBack->CursorTop(wCursorTop);
		}
		return(true);
	}

	tBool tWordProcess::UndoDeleteRange(tUndoWordDelete* sUndo) {
		tCursorWord wCursor = m_Cursor;

		if (wCursor.DivideRun()) {}
		tBool wIsFirst = true;
		tParagraphVector* wParagraphVector = sUndo->ParagraphVector();
		for (auto wParagraph : *wParagraphVector) {
			for (auto wRun : wParagraph->m_RunVector) {
#ifdef debugword
				cout << wCursor.Debug();
				cout << wCursor.Paragraph()->Debug();
#endif

				if (wCursor.m_Run < wCursor.Paragraph()->Size()) {
					wCursor.InsertRun(wRun);
					if (wIsFirst) {
						wCursor.MergeLeftRun();
					}
					wCursor.RunNext();
				} else {
					wCursor.PushRun(wRun);
				}
				
				if (wRun->m_TypeRun == tTypeRun::Return) {
					wIsFirst = true;
					wCursor.DivideParagraph();
					wCursor.m_Run = 0;
					wCursor.m_Char = 0;
					wCursor.m_Paragraph++;
				}

				wIsFirst = false;
			}
			wParagraph->m_RunVector.clear();
			delete(wParagraph);
		}
		wCursor.MergeLeftRun();

		// Set Curor Select
		m_CursorSelect = sUndo->CursorSelect(); // wCursor;
			
		// 4 renum paragraph
		RenumParagraph(m_Cursor.m_Paragraph);
		
		// Erase all render paragraph
		if (m_CallBack != nullptr) {
			m_CallBack->FreeAllParagraphRender();
		}
#ifdef debugword
		cout << "Key -----------------" << endl;
		cout << wCursor.Paragraph()->Debug();
		cout << wCursor.Debug();
#endif

		return(true);
	}


#ifdef checkword
	void tWordProcess::Check() {
		// Verify Cursor
		tRun* wRun = m_Cursor.Run();
		tWordFormat* wWordFormat=nullptr;
		tRun* wLastRun = nullptr;
		tCursorIndex wNumParagraph = 0;
		for (auto wParagraph : m_ParagraphVector) {
			assert(wParagraph->NumParagraph() == wNumParagraph++);
			assert(wParagraph->m_RunVector.size() != 0);
			for (auto wRun : wParagraph->m_RunVector) {
				// Verify if Merge & Divide Run is Correct
				if (wRun->TypeRun() == tTypeRun::Word) {
					if (wWordFormat != nullptr) {
						if (wWordFormat == wRun->WordFormat()) {
							tString w1 = Utf16ToUtf8(wLastRun->String());
							tString w2 = Utf16ToUtf8(wRun->String());
							cout << "Run with same format >" << w1 << "<>" << w2 << "<" << endl;
#ifdef debugword
							cout << wParagraph->Debug();
#endif
						}
						assert(wWordFormat != wRun->WordFormat());
					}
					wWordFormat = wRun->WordFormat();
					wLastRun = wRun;
				} else {
					wWordFormat = nullptr;
				}
				assert(wRun->String() != u"");
			}
		}
		// Check and callBack for rendering
		if (m_CallBack != nullptr) {
			m_CallBack->Check();
		}

	};
#endif // checkword

	tBool tWordProcess::operator == (const tWordProcess sWordProcess) {
		if (m_Cursor != sWordProcess.m_Cursor) return(false);
		//if (m_CursorSelect != sWordProcess.m_CursorSelect) return(false);

		if (m_ParagraphVector.size() != sWordProcess.m_ParagraphVector.size()) return(false);
		for (tSize wInd = 0; wInd < m_ParagraphVector.size(); wInd++) {
			if (*m_ParagraphVector[wInd] != *sWordProcess.m_ParagraphVector[wInd]) {
#ifdef checkword
				cout << "Paragraph " << wInd << " Error !" << endl;
				cout << "Original " << m_ParagraphVector[wInd]->Debug();
				cout << "Copy " << sWordProcess.m_ParagraphVector[wInd]->Debug();
#endif
				return(false);
			}
		}
		return(true);
	}



}; // end of name space SkUI
