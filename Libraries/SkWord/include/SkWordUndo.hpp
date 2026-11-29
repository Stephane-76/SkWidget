//=============================================================================
// SkWord Undo Redo
//=============================================================================
#ifndef SkWordUndo_hpp
#define SkWordUndo_hpp

#include "../include/SkWordRender.hpp"
#include <SkTypes.hpp>
#include <SkUndoRedo.hpp>
#include <vector>
using namespace SkRoot;

namespace SkWord {

	//=========================================================================
	//! Ancesto Undo Redo for Word
	class tUndoWord : public SkRoot::tUndo {
	protected:
		tCursorWord  m_Cursor;
		tCursorWord  m_CursorSelect;

		tCursorWord  m_CursorTop;
#ifdef checkword
		tWordProcess* m_WordProcess;
#endif
	public:
		/// @brief		Constructor tUndoWord.
		tUndoWord(tCursorWord sCursor, tCursorWord sCursorSelect,tCursorWord sCursorTop);

		/// @brief		destructor tUndoWord.
		~tUndoWord() override;
		
		/// @brief		Return cursor begin.
		/// @return		tCursorWord
		tCursorWord  Cursor();

		/// @brief		Return cursor end.
		/// @return		tCursorWord
		tCursorWord  CursorSelect();

		/// @brief		Set cursor Top.
		/// @param[in] 	tCursorWord sCursor
		void CursorTop(tCursorWord sCursor);

		/// @brief		Return cursor Top.
		/// @return		tCursorWord
		tCursorWord  CursorTop();

		/// @brief      Apply Do.
		/// @return     tBool false if not Ok
		virtual tBool Do() override;

		/// @brief      Apply Undo.
		/// @return     tBool false if not Ok
		virtual tBool Undo() override;
	};

	class tUndoWordDelete;
	
	class tUndoWordInsert : public tUndoWord {
	private:
		t16Char 		m_Char;
		tCursorWord	m_CursorAfter;
		tWordFormat*	m_WordFormat;	
		// For insert in Select
		tUndoWordDelete* m_UndoDelete;
	public:
		/// @brief		Constructor tUndoWordInsert.
		tUndoWordInsert(tCursorWord sCursor, tCursorWord sCursorSelect, tCursorWord sCursorTop, t16Char sChar, tWordFormat* sWordFormat);

		/// @brief		destructor tUndoWordInsert.
		~tUndoWordInsert() override;

		// @brief		Clear (WordFormat)
		void Clear();

		/// @brief		return char;
		/// @return		t16Char;
		t16Char Char();

		/// @brief		return format.
		/// @return		tWordFormat*
		tWordFormat* WordFormat();
		
		/// @brief      Apply Do.
		/// @return     tBool false if not Ok
		virtual tBool Do() override;

		/// @brief      Apply Undo.
		/// @return     tBool false if not Ok
		virtual tBool Undo() override;
	};
	
	class tUndoWordDelete : public tUndoWord {
	private:
		tBool 			m_Left; // Backspace or delete (Window Only)
		// For Char only
		t16Char			m_Char;
		tWordFormat*	m_WordFormat;
		tCursorWord	m_CursorAfter;
		// For Select (Save and keep selection)
		tParagraphVector	m_SaveParagraphVector;
		
	public:
		/// @brief		Constructor tUndoWordDelete.
		tUndoWordDelete(tCursorWord sCursor, tCursorWord sCursorSelect, tCursorWord sCursorTop, tBool sLeft);

		/// @brief		Destructor tUndoWordDelete.
		~tUndoWordDelete() override;

		// @brief		Clear (WordFormat)
		void Clear();

		/// @brief		return Left. (Back)
		/// @return		tBool
		tBool Left();

		/// @brief		return char.
		/// @return		t16Char
		t16Char Char();
		
		/// @brief		set char.
		/// @param[in] 	sChar t16Char
		void Char(t16Char sChar);

		/// @brief		return format.
		/// @return		tWordFormat*
		tWordFormat* WordFormat();

		/// @brief		set format;
		/// @param[in] 	sFormat tWordFormat*
		void WordFormat(tWordFormat* sFormat);

		tParagraphVector* ParagraphVector();
		void PushParagraph(tParagraph* sParagraph);

		/// @brief      Apply Do.
		/// @return     tBool false if not Ok
		virtual tBool Do() override;

		/// @brief      Apply Undo.
		/// @return     tBool false if not Ok
		virtual tBool Undo() override;
	};

	// One axis of a run's face. The others stay as they are on each run.
	enum class tWordFormatAxis {
		Name,
		Size,
		Weight,
		Italic,
		Underline,
		Strike
	};

	// Builds the shared format with one axis replaced. The caller owns the reference.
	tWordFormat* MapWordFormat(tWordFormat* sBase, tWordFormatAxis sAxis, tString sName, tUnitCss sSize, tInt sWeight, tBool sItalic, tBool sUnderline, tBool sStrike);

	// Restyles the selection. Each run keeps the axes that were not asked for.
	class tUndoWordFormat : public tUndoWord {
	private:
		tWordFormatAxis m_Axis;
		tString			m_Name;
		tUnitCss		m_Size;
		tInt			m_Weight;
		tBool			m_Italic;
		tBool			m_Underline;
		tBool			m_Strike;
		// Character offsets captured before the runs are split. They survive a merge.
		tCursorIndex	m_CaretParagraph;
		tCursorIndex	m_CaretOffset;
		tCursorIndex	m_SelectParagraph;
		tCursorIndex	m_SelectOffset;
		tCursorIndex	m_FirstParagraph;
		tCursorIndex	m_LastParagraph;
		struct tPiece {
			tSize			m_Count;
			tWordFormat*	m_Old;
			tWordFormat*	m_New;
		};
		std::vector<tPiece> m_Pieces;
		tBool			m_Captured;

		tWordFormat* Map(tWordFormat* sBase);
		tBool Capture();
		void ApplyPieces(tBool sNew);
		void MergeRange();
		void RestoreSelection();
		void ReleasePaint();
	public:
		tUndoWordFormat(tCursorWord sCursor, tCursorWord sCursorSelect, tCursorWord sCursorTop,
			tWordFormatAxis sAxis, tString sName, tUnitCss sSize, tInt sWeight, tBool sItalic, tBool sUnderline, tBool sStrike);
		~tUndoWordFormat() override;

		tBool Do() override;
		tBool Undo() override;
	};

	// Sets left, center or right on the paragraphs touched by the selection.
	class tUndoWordAlign : public tUndoWord {
	private:
		tTextAlign		m_Align;
		tCursorIndex	m_First;
		tCursorIndex	m_Last;
		struct tSaved {
			tCursorIndex	m_Paragraph;
			tTextAlign		m_Old;
		};
		std::vector<tSaved> m_Saved;
		tBool			m_Captured;

		void Apply(tBool sNew);
		void ReleasePaint();
	public:
		tUndoWordAlign(tCursorWord sCursor, tCursorWord sCursorSelect, tCursorWord sCursorTop,
			tCursorIndex sFirst, tCursorIndex sLast, tTextAlign sAlign);
		~tUndoWordAlign() override;

		tBool Do() override;
		tBool Undo() override;
	};

	// One undo step for a whole paste. The inserts are applied while the
	// paste is built; Do() replays them only on redo.
	class tUndoWordPaste : public SkRoot::tUndo {
	private:
		std::vector<tUndo*> m_Steps;
		tBool m_Live;
	public:
		tUndoWordPaste();
		~tUndoWordPaste() override;

		void Push(tUndo* sStep);
		tBool Empty();

		tBool Do() override;
		tBool Undo() override;
	};


}

#endif