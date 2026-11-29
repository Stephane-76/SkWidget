//=============================================================================
// SkWordRender 
/**
 * @page SkWord  Word Processor rendering with SKIA
 * @par
 * @par  For rendering  
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkWordRender_hpp
#define SkWordRender_hpp



#ifdef _DEBUG
#define _DebugDrawFont
#endif

#include "SkWord.hpp"

using namespace SkRoot;
using namespace SkFormat;
using namespace SkUI;

namespace SkWord {
	class tRenderLine;
	class tRenderCursorWord;
	class tRenderWordProcess;

	//! SkRenderRun ===========================================================
	class tRenderRun : public tClass {
	private:
		friend class tRenderWordProcess;
		friend class tRenderCursorWord;
		friend class tRenderParagraph;
		friend class tRenderLine;
		tRun*			m_Run;
		tRenderLine*	m_RenderLine;

		vector<SkScalar> m_CharSize;

		SkFontMetrics	m_FontMetrics;

		SkScalar		m_PosX;

		SkScalar		m_TextWidth;
		SkScalar		m_TextHeight;
		//! Distance between two tab stops. Only set for a tab run.
		SkScalar		m_TabStop;
#ifdef DebugDrawFont
		SkRect DebugDraw(tInt sCharPos);
#endif
	public:
		tRenderRun(tRun* sRun, tRenderLine* sRenderLine, SkScalar sPosX);
		tRenderRun(const tRenderRun& sRun);
		~tRenderRun();

		void TextHeight(SkScalar sTextHeight);
		SkScalar TextHeight();

		SkScalar TextWidth();

		SkScalar TextWidthPos(tSize sPos);

		void FontMetrics(SkFontMetrics sFontMetrics);
		SkFontMetrics FontMetrics();

		SkScalar RelativePosX();
		SkScalar RelativePosY();

		tSize Size();

		SkScalar CharSize(tSize sPos);

		tRun* Run();

		void TextAdvances(SkPaint* sPaint ,SkScalar sZoom);

		//! Tab run only: sets the width up to the next tab stop. sOffsetX is the
		//! distance from the left edge of the line. Call it after TextAdvances.
		void TabAdvance(SkScalar sOffsetX);

		void Draw(SkCanvas* sCanvas, SkPaint* sPaint, SkScalar sZoom);
	};

	typedef vector <tRenderRun> tRenderRunVector;
	class tRenderParagraph;

	//! SkRenderLine ==========================================================
	class tRenderLine : public tClass {
	private:
		//! Render paragraph owner
		tRenderParagraph*	m_RenderParagraph;
		//! Position Y
		SkScalar			m_PosY;
		//! Height of line
		SkScalar			m_Height;

		//! Stock for Maximum size
		SkFontMetrics m_FontMetrics;

		friend class tRenderCursorWord;
		friend class tRenderParagraph;
		friend class tRenderWordProcess;
		tRenderRunVector m_RenderRunVector;
	public:
		tRenderLine(tRenderParagraph* sRenderParagraph, SkScalar sPosY);
		tRenderLine(const tRenderLine& sRenderLine);

		virtual ~tRenderLine();

		void Height(SkScalar sHeight);
		SkScalar Height();

		SkScalar PosY();

		SkScalar RelativePosX();
		SkScalar RelativePosY();
		
		void FontMetrics(SkFontMetrics sFontMetrics);
		SkFontMetrics FontMetrics();

		tSize Size();

		tRenderRun* LastRenderRun();
		tRenderRun* FirstRenderRun();

		tRenderRun* AddRenderRun(tRenderRun sRenderRun);

		void Draw(SkCanvas* sCanvas, SkPaint* sPaint, SkScalar sZoom);

		tBool SetRenderCursorByPosition(SkScalar sX,tRenderCursorWord& sRenderCursor);
		tBool SetRenderCursorByCursor(tCursorWord sCursor, tRenderCursorWord& sRenderCursor);

#ifdef checkword
		void Check();
#endif
	};
	typedef vector <tRenderLine*> tRenderLineVector;

	//! SkRender Paragraph ====================================================
	class tRenderParagraph : public tClass {
	private:
		friend class tRenderCursorWord;

		tParagraph*	m_Paragraph;
		SkScalar		m_PosX;
		SkScalar		m_PosY;

		//! {0,0,,Right,Bottom }
		//! For Scroll
		SkRect			m_Rect;

		// Render Line
		tRenderLineVector   m_RenderLineVector;

		tRenderLine* AddRenderLine(tRenderLine* sRenderLine);

		void MakeRun(tRenderWordProcess* sRenderWordProcess, SkPaint* sPaint, SkPoint& sCurrentPoint, SkScalar sZoom);
		// Shifts a finished line for center and right. A line wider than the view stays put.
		void AlignLine(tRenderLine* sLine);
	public:
		tRenderParagraph(tParagraph* sParagraph);
		~tRenderParagraph();

		void Clear();

		tSize Size();

		tParagraph* Paragraph();

		tRenderLine* RenderLine(tSize sRenderLine);
		tRenderRun* RenderRun(tSize sRenderLine, tSize sRenderRun);
		
		void PosX(SkScalar sPosX);
		void PosY(SkScalar sPosY);

		SkScalar PosX();
		SkScalar PosY();

		SkScalar Diff(tRenderCursorWord sRenderCursor);

		SkRect Rect();

		SkScalar Height();

		void MakeLine(tRenderWordProcess* sRenderWordProcess);

		void Draw(tRenderCursorWord sRenderCursor,SkCanvas* sCanvas, SkPaint* sPaint, SkScalar sZoom);

		tBool SetRenderCursorByPosition(SkScalar sX, SkScalar  sY, tRenderCursorWord& sRenderCursor);
		tBool SetRenderCursorByCursor(tCursorWord sCursor, tRenderCursorWord& sRenderCursor);

#ifdef checkword
		void Check();
#endif
	};
	typedef map<tParagraph*, tRenderParagraph*> tRenderParagraphMap;

	//! SkRenderCursorWord ====================================================
	class tRenderCursorWord : public tClass {
	private:
		friend class tRenderWordProcess;
		tRenderWordProcess* m_RenderWordProcess;

		void ScrollTop(tRenderCursorWord sRenderCursorWord);
		// One visual line, without scrolling. Page moves scroll once at the end.
		tBool StepLine(tBool sDown);
		tBool PageMove(tBool sDown);
	public:
		tCursorIndex	m_Paragraph;
		tCursorIndex	m_RenderLine;
		tCursorIndex	m_RenderRun;
		tCursorIndex    m_Char;
	public:
		tRenderCursorWord(tRenderWordProcess* sRenderWordProcess);

		// Set Cursor =========================================================
		tCursorWord CursorWord();
		void CursorWord(tCursorWord sCursor);

		tRenderParagraph* RenderParagraph();
		tRenderLine* RenderLine();
		tRenderRun* RenderRun();

		void Char(tCursorIndex sChar);
		tCursorIndex Char();


		void ResetBottomToTop();
		void ResetTop();

		tCursorIndex RunIndex();

		// Shift cursor =======================================================
		void GotoTop();
		void GotoEnd();

		tBool ParagraphNext();
		tBool ParagraphPrec();

		tBool LineNext();
		tBool LinePrec(tBool sEnd=true);

		// One view height. Page Up and Page Down on every platform.
		tBool PageNext();
		tBool PagePrec();

		tBool RunNext();
		tBool RunPrec();

		tBool Next();
		tBool Prec();

		tBool RunRight();
		tBool RunLeft();

		tBool CharRight();
		tBool CharLeft();

		// Ctrl+Right / Ctrl+Left. Lands on the first character of the next or previous word.
		tBool WordRight();
		tBool WordLeft();

		// Move the caret to the glyph edge closest to this visual x on the current line.
		void PlaceAtVisualX(SkScalar sX);

		SkRect Caret();

		SkRect CaretSelect(tBool sRight=true);

#ifdef debugword
		void Debug();
#endif

		// Logical operator. All six derive from Compare so they cannot disagree.
		tInt Compare(const tRenderCursorWord& sCursor) const;
		// Paragraph and line only. Use it against the Top/Bottom line markers.
		tInt CompareLine(const tRenderCursorWord& sCursor) const;
		tBool operator < (const tRenderCursorWord& sCursor);
		tBool operator > (const tRenderCursorWord& sCursor);
		tBool operator <= (const tRenderCursorWord& sCursor);
		tBool operator >= (const tRenderCursorWord& sCursor);
		tBool operator == (const tRenderCursorWord& sCursor);
		tBool operator != (const tRenderCursorWord& sCursor);

		// Logical operator with SkCursorWord
		tBool operator < (const tCursorWord& sCursor);
		tBool operator > (const tCursorWord& sCursor);
		tBool operator <= (const tCursorWord& sCursor);
		tBool operator >= (const tCursorWord& sCursor);
		tBool operator == (const tCursorWord& sCursor);
		tBool operator != (const tCursorWord& sCursor);
	};


	class tkWordApi;

	//! CallBack with WordProcess for Rendering & cursor ======================
	class tRenderWordProcessCallback : public tWordProcessCallBack {
	private:
		tRenderWordProcess* m_RenderWordProcess;
	public:
		tRenderWordProcessCallback(tRenderWordProcess* sRenderWordProcess);

		virtual void FreeAllParagraphRender() override;
		virtual void FreeParagraphRender(tParagraph* sNumParagraph) override;
		

		virtual void CursorTop(tCursorWord sCursor) override;
		virtual void Cursor(tCursorWord sCursor) override;
#ifdef checkword
		virtual void Check() override;
#endif
	};

	//! SkRenderWordProcess ===================================================
	class tRenderWordProcess : public tClass {
	private:
		friend class tRenderCursorWord;
		tWordProcess*	m_WordProcess;
		tWidget*		m_Parent;
		SkRect			m_Rect;

		//! Cursor for rendering ==============================================
		tRenderCursorWord	m_RenderCursorTop;
		tRenderCursorWord	m_RenderCursorBottom;
		//! True when the bottom line does not fit entirely in the view.
		//! When false the whole text is visible and no scroll down is needed.
		tBool				m_BottomClipped;
		// Default false: Return is swallowed and does not insert a paragraph.
		tBool				m_AllowReturn;
		// Default false: a Tab character is swallowed and is not inserted.
		tBool				m_AllowTab;
		// Default false: a line wider than the view stays on one line and scrolls.
		tBool				m_Wrap;
		// Content x hidden at the left of the view. Zero while wrapping.
		SkScalar			m_ScrollX;
		// Leftover trackpad pixels, until they add up to one line.
		SkScalar			m_WheelCarry;

		void EnsureHorizontalScroll(tRenderCursorWord sCursor);
		// Drops the cached line of the logical caret so the next layout measures the new glyphs.
		void ReleaseCaretLayout();

		//! Cursor for selection ==============================================
		tRenderCursorWord	m_RenderCursor;
		tRenderCursorWord	m_RenderCursorSelect;

		//! Map of Paragraph ==================================================
		tRenderParagraphMap m_RenderParagraphMap;

		// Mouse
		tBool				m_Click;
		// Last pointer position of the drag, in the coordinates of the mouse events.
		// The auto scroll reads it when the pointer rests outside the view.
		SkScalar			m_DragX;
		SkScalar			m_DragY;
		// Visual x kept across Up and Down. Cleared by a horizontal move.
		tBool				m_CaretGoal;
		SkScalar			m_CaretGoalX;
		// KeyBoard 
		tBool				m_Shift;
		tBool				m_Ctrl;
#ifdef __APPLE__
        tBool               m_Command;
#endif
		//! Api Word
		tkWordApi*			m_Api;

		// Method 
		//! Rebuilds the layout when a style change dropped it.
		void EnsureParagraphRender();
		tBool SetRenderCursorByPosition(SkScalar sX, SkScalar  sY, tRenderCursorWord& sRenderCursor);
		tBool SetRenderCursorByCursor(tCursorWord sCursor, tRenderCursorWord& sRenderCursor);

		//! Move the end of the selection to the pointer. Above or below the view,
		//! it goes to the first or last line shown (no scroll here).
		void ExtendSelectionTo(SkScalar sX, SkScalar sY);
		//! Scroll the view by one line. False at the start or the end of the text.
		//! The caret stays where it is.
		tBool ScrollOneLine(tBool sDown);

		//! For SkCursorTop
		tBool SetRenderCursorLineByCursor(tCursorWord sCursor, tRenderCursorWord& sRenderCursor);

		SkRect GetRectCursor(tRenderCursorWord& sRenderCursor, tBool sRight = true);

		//! True when the line of the cursor is not entirely visible below.
		tBool IsBelowView(const tRenderCursorWord& sRenderCursor) const;

		//! Ctrl held, or Command on Apple: the key is a shortcut, not a character.
		tBool ShortcutHeld() const;
		//! Run the shortcut for a letter (a c v x y z, any case). False if unknown.
		//! Shift+Z is redo, the same chord as Command+Shift+Z on macOS.
		tBool Shortcut(t16Char sChar, skui::ModifierKey sModifierKey);

		//! Tab while text is selected. Inserts a tab at the start of each
		//! paragraph in the selection and leaves the text in place.
		tBool IndentSelection();

		//! Clipboard (tApplication::Clipboard) ===============================
		//! Select every character. Ctrl+A, or Command+A on Apple.
		tBool SelectAll();
		//! Copy the selection as plain text. False when nothing is selected.
		tBool Copy();
		//! Copy then delete the selection. False when nothing is selected.
		tBool Cut();
		//! Insert the clipboard text at the cursor, replacing the selection.
		tBool Paste();
	public:
		tRenderWordProcess(tWordProcess* sWordProcess,tWidget* sParent);

		~tRenderWordProcess();

		void Clear();
		
		void ClearParagrahRender();

		tWordProcess* WordProcess();

		// The editor owns the API. Typing, cut and undo go through it.
		void Api(tkWordApi* sApi);

		SkRect Rect();

		// Default false: the Return key does not insert a paragraph.
		void AllowReturn(tBool sAllow);
		tBool AllowReturn();
		// Default false: a Tab character is not inserted (a pasted tab becomes a space).
		void AllowTab(tBool sAllow);
		tBool AllowTab();
		// Default false: a line wider than the view is not wrapped. The view scrolls.
		void Wrap(tBool sWrap);
		tBool Wrap();

		// Shift+Tab. Removes one indent from the caret paragraph, or from each
		// selected paragraph: one leading tab, or up to four leading spaces.
		tBool Outdent();

		tWidget* Parent();

		void Cursor(tCursorWord sCursor);
		tCursorWord Cursor();

		void CursorTop(tCursorWord sCursor);
		tCursorWord CursorTop();

		void RenderCursorTop(tRenderCursorWord sRenderCursor);
		tRenderCursorWord RenderCursorTop();


		//! Paragraph ===================================================================
		tRenderParagraph* RenderParagraph(tParagraph* sParagaraph);

		tRenderParagraph* AddRenderParagraph(tParagraph* sParagraph);
		tBool DeleteRenderParagraph(tParagraph* sParagaraph);

		void ShowCursor();
		void HideCursor();

		void MakeParagraphRender(tRenderCursorWord sRenderCursorTop,
								 tRenderCursorWord& sRenderCursorBottom,
								 SkPaint* sPaint);

		void Draw(SkRect sRect, SkCanvas* sCanvas, SkPaint* sPaint);

		// Invalidate Text (Paragraph, line, run Render...)
		void InvalidateText();
		// Projects the visual caret from the logical one, rebuilds its line and
		// scrolls the window until the caret is visible.
		void FollowCaret();
		void InvalidateTextCursor();

		// True when a line is hidden above or below the window.
		tBool CanScrollVertical();
		// Moves the window by whole lines. The caret does not move.
		// A positive count moves toward the end of the text.
		tBool ScrollView(tInt sLines);
		// Trackpad pixels. A positive delta moves toward the start, as a wheel notch does.
		tBool ScrollPixels(SkScalar sDeltaY);

		// Event ========================================================================
		tBool onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey);
		tBool onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey);
		tBool onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey);
		//! True while the mouse button is held (a drag selection may be running).
		tBool Dragging();
		//! Call on a timer during a drag. While the pointer rests above or below the
		//! view, scrolls the text and extends the selection. True when it scrolled.
		tBool AutoScrollDrag();

		tBool onChar(t16Char sChar, skui::ModifierKey sModifierKey); 

		tBool onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey);

		tBool onResize(SkScalar sWidth, SkScalar sHeight);

#ifdef checkword
		void Check();
#endif
	};
}

#endif
