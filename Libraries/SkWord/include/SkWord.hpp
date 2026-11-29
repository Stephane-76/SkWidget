//=============================================================================
// SKWord 
/**
 * @page SkWord  Word Processor
 * @par
 * @par  defines  element for word 
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkWord_hpp
#define SkWord_hpp

#include "../include/SkWordFormat.hpp"
#include <SkUtf.hpp>


#ifdef _DEBUG
#define checkword
#define debugword
#endif 


using namespace SkRoot;
using namespace SkFormat;

namespace SkWord {

	// Define type for cursor
	typedef tInt tCursorIndex;

	const t16Char kReturn = u'\n';
	const t16Char kTab = u'\t';
	const t16Char kSpace = u' ';
	const t16Char kEnd = u'\26';

	class tParagraph;
	class tWordProcess;

	class tUndo;

	enum class tTypeRun {
		Word = 0,
		Return,
		Tab,
		Space,
		Bullet,
		EndOfText = 6
	};

	class tCursorWord;


	class tRun : public tClass {
	private:
		friend class tWordProcess;
		friend class tParagraph;
		friend class tCursorWord;
		t16String		m_String;
		tTypeRun        m_TypeRun;
		tWordFormat*	m_WordFormat;
	public:
		/// @brief      Constructor SkRun.
		tRun();

		/// @brief      Constructor SkRun with parameters.
		/// @param[in]  sWordFormat tWordFormat
		/// @param[in]  tTypeRun sTypeRun
		/// @param[in]  sString		tString
		tRun(tWordFormat* sWordFormat, t16String sString);


		/// @brief      Constructor copy SkRun.
		/// @param[in]  sWordFormat tWordFormat
		/// @param[in]  sRun		constSkRun&
		tRun(const tRun& sRun);

		/// @brief      Destructor SkRun.
		~tRun();

		/// @brief      Method Clear for SkAllocator.
		void Clear();

		/// @brief      Retun Size of String.
		/// @return		tSize
		tSize Size();

		/// @brief      Set WordFormat.
		/// @param[in]  sWordFormat tWordFormat*
		void WordFormat(tWordFormat* SWordFormat);

		/// @brief      Get WordFormat.
		/// @return		tWordFormat*
		tWordFormat* WordFormat();

		/// @brief      Get TypeRun.
		/// @return		tWordFormat*
		tTypeRun  TypeRun();

		/// @brief      Set String.
		/// @param[in]  sString t16String
		void  String(t16String sString);

		/// @brief      Get String.
		/// @return	    t16String
		t16String String();

		bool operator == (const tRun& sRun);
		bool operator != (const tRun& sRun);

#ifdef debugword
		tString  Debug();
#endif

	};
	typedef vector<tRun*> tRunVector;

	class tParagraph : public tClass {
	private:
		friend class tWordProcess;
		friend class tCursorWord;
		tRunVector	m_RunVector;

		//! Format Text =======================================================
		tTextAlign	m_TextAlign;

		//! Line Height =======================================================
		tUnitCss	m_LineHeight;

		//! For Rendering =====================================================
		tCursorIndex m_NumParagraph;
	public:
		tParagraph();
		tParagraph(const tParagraph& sParagraph);
		~tParagraph();

		void Clear();

		tBool IsEmpty();

		// For Rendering (Get num of paragraph)
		tCursorIndex NumParagraph();
		void NumParagraph(tCursorIndex sNumParagraph);

		tCursorIndex RunIndex(tRun* sRun);
		tSize Size();

		tRun* Run(tSize sPos);

		/// @brief      Push run.
		/// @param[in]  sRun SkRun*
		void PushRun(tRun* sRun);

		// Format Text ========================================================
		tTextAlign TextAlign();
		void TextAlign(tTextAlign sTextAlign);

		tUnitCss LineHeight();
		void LineHeight(tUnitCss sLineHeight);

		/// @brief      Copy without run.
		/// @param[in]  sParagraph SkParagraph*
		void CopyWithoutRun(tParagraph* sParagraph);

		bool operator == (const tParagraph& sParagraph);
		bool operator != (const tParagraph& sParagraph);

#ifdef debugword
		tString Debug();
#endif
	};

	typedef vector<tParagraph*> tParagraphVector;

	class tCursorWord : public tClass {
	private:
		tWordProcess*  m_WordProcess;
	public:
		// Logical place in the document: paragraph, run, character.
		// The view projects a line and a glyph from these in FollowCaret.
		// Scrolling the window does not write them.
		tCursorIndex	m_Paragraph;
		tCursorIndex	m_Run;
		tCursorIndex    m_Char;
	public:
		tCursorWord(tWordProcess* sWordProcess);
		tCursorWord(tWordProcess* sWordProcess, tCursorIndex sParagraph, tCursorIndex sRun, tCursorIndex sChar);
		tCursorWord(const tCursorWord& sCursor);

		void WordProcess(tWordProcess* sWordProcess);
		tWordProcess* WordProcess();
		
		// Cursor initialization ====================================================
		void Initialize();

		void SetInactive();

		tBool Active();

		// Get element
		tParagraph* Paragraph();
		tRun* Run();
		t16Char* CharPt();

		void Char(tCursorIndex sChar);
		tCursorIndex Char();

		tSize Size();

		void GotoTop();
		void GotoEnd();

		void GotoRunTop();
		void GotoRunEnd();

		// Next Prec
		tBool ParagraphNext();
		tBool ParagraphPrec();

		tBool RunNext();
		tBool RunPrec();

		tBool Next();
		tBool Prec();

		tBool Right();
		tBool Left();

		// Test Position ======================================================
		tBool BeginParagraph();
		tBool EndParagraph();

		tBool BeginWord();
		tBool EndWord();

		tBool RunEquals(const tCursorWord& sCursor);


		void ResetParagraph();

		// Action =============================================================
		/// @brief      Push run.
		/// @param[in]  sRun SkRun*
		void PushRun(tRun* sRun);

		/// @brief      Insert run.
		/// @param[in]  sRun SkRun*
		void InsertRun(tRun* sRun);

		/// @brief      Delete run.
		void DeleteRun();


		/// @brief      Merge left run.
		/// @return		tBool
		tBool MergeLeftRun();

		/// @brief      Merge Right run.
		/// @return		tBool
		tBool MergeRightRun();

		/// @brief      Divide run.
		/// @return		tBool
		tBool DivideRun();

		/// @brief      Insert paragraph.
		void InsertParagraph();

		/// @brief      Delete paragraph.
		void DeleteParagraph();

		/// @brief      merge paragraph.
		void MergeParagraph();

		/// @brief      Divide paragraph.
		void DivideParagraph();

#ifdef debugword
		tString Debug();
#endif

		//! Logical cursor operation
		bool operator < (const tCursorWord& sCursor);
		bool operator > (const tCursorWord& sCursor);
		bool operator <= (const tCursorWord& sCursor);
		bool operator >= (const tCursorWord& sCursor);
		bool operator == (const tCursorWord& sCursor);
		bool operator != (const tCursorWord& sCursor);

		//! Operator =
		const tCursorWord& operator = (const tCursorWord& sCursor);
	};

	class tUndoWordInsert;
	class tUndoWordDelete;

	// For CallBack on rendering ==============================================
	class tWordProcessCallBack : public tVirtualClass {
	public:
		tWordProcessCallBack();

		virtual void FreeAllParagraphRender();

		virtual void FreeParagraphRender(tParagraph* sParagraph);

		virtual void CursorTop(tCursorWord sCursor);
		virtual void Cursor(tCursorWord sCursor);
		virtual void CursorSelect(tCursorWord sCursor);

#ifdef checkword
		virtual void Check();
#endif
	};

	// Container word Processing ==============================================
	class tWordProcess : public tClass {
	private:
		friend class tCursorWord;
		// Cursor & Cursor Select
		tCursorWord		m_Cursor;
		tCursorWord		m_CursorSelect;
		
		//! Paragraph
		tParagraphVector	m_ParagraphVector;
		tParagraph*		m_CurrentParagraph;
		tWordFormat*		m_DefaultFormat;

		tWordProcessCallBack* m_CallBack;
	public:
		tWordProcess();

		tWordProcess(const tWordProcess& sWordProcess);

		~tWordProcess();

		void Cursor(tCursorWord sCursor);
		tCursorWord Cursor();
		
		void CursorSelect(tCursorWord sCursor);
		tCursorWord CursorSelect();

		void RazSelect();
				
		tWordFormat* DefaultFormat();
		void DefaultFormat(tWordFormat* sDefautlFormat);
				
		tWordProcessCallBack* WordProcessCallBack();
		void WordProcessCallBack(tWordProcessCallBack* sWordProcessCallBack);

		// CallBack
		void ResetParagraph(tCursorIndex sParagraphIndex);

		void RenderCursorTop(tCursorWord& sCursor);
		
		// Renum paragraph for rendering
		void RenumParagraph(tCursorIndex sNumParagraph);

		tSize ParagraphCount();

		/// @brief      Replace every paragraph. Takes ownership and clears sParagraphs.
		/// @param[in]  sParagraphs tParagraphVector
		void ReplaceParagraphs(tParagraphVector& sParagraphs);

		void PushEndOfText();
		// An editor created with no text has no paragraph. The first key would
		// otherwise render a null paragraph.
		void EnsureDocument();

		tParagraph* Paragraph(tCursorIndex sParagraph);
		tRun* Run(tCursorIndex sParagraph, tCursorIndex sRun);
		t16Char* CharPt(tCursorIndex sParagraph, tCursorIndex sRun, tCursorIndex sChar);

		void Text(tWordFormat* sWordFormat, t16String sText);
		t16String Text();

		/// @brief      Plain text between two cursors, in any order (end excluded).
		/// @param[in]  sBegin tCursorWord
		/// @param[in]  sEnd tCursorWord
		/// @return     t16String
		t16String Text(tCursorWord sBegin, tCursorWord sEnd);
		
		// Commands ==================================================================
		tBool InsertChar(tUndoWordInsert* sUndo);

		tBool DeleteChar(tUndoWordDelete* sUndo);

		tBool DoDeleteRange(tUndoWordDelete* sUndo);

		tBool UndoDeleteRange(tUndoWordDelete* sUndo);

#ifdef checkword
		void Check();
#endif // checkword

		tBool operator == (const tWordProcess sWordProcess);

	};



} // end of namespace SkUI

#endif
