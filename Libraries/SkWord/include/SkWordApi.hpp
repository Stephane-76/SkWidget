//=============================================================================
// SkWord API
//=============================================================================
#ifndef SkWordApi_hpp
#define SkWordApi_hpp

#include <SkWidget.hpp>
#include <SkApplication.hpp>
#include <SkUndoRedo.hpp>

#include "../include/SkWordRender.hpp"
#include "../include/SkWordUndo.hpp"

using namespace SkRoot;

namespace SkWord {

	//=========================================================================
	//! Low level API with Word
	class tkWordApi : tClass {
	private:
		tWordProcess*		m_Word;
		tRenderWordProcess*	m_Render;
		// Face used by the next inserted character when nothing is selected.
		tWordFormat*		m_Typing;

		tWordFormat* CaretFormat();
		tWordFormat* CurrentFormat();
		// A character inside the selection while dragging, otherwise the caret.
		tCursorWord FocusCursor();
		tWordFormat* FocusFormat();
		tBool HasSelection();
		void Apply(tWordFormatAxis sAxis, tString sName, tUnitCss sSize, tInt sWeight, tBool sItalic, tBool sUnderline, tBool sStrike);
		void TypingFormat(tWordFormat* sFormat);
	public:
		/// @brief      Constructor. The editor owns this object.
		tkWordApi(tWordProcess* sWord, tRenderWordProcess* sRender);

		/// @brief      Destructor SkApi.
		~tkWordApi();

		// Undo Redo ======================================================
		/// @brief      Apply do.
		// @param[in]  sUndo SkUndo*
		/// @return     tBool false if not Ok
		tBool Do(SkRoot::tUndo* sUndo);

		// Interface Undo =====================================================
		/// @brief      Undo.
		void Undo();

		/// @brief      Redo.
		void Redo();

		// The selection, or the next typed characters when the caret is alone.
		void FontName(tString sName);
		tString FontName();
		void FontSize(tUnitCss sSize);
		tUnitCss FontSize();
		void Bold(tBool sBold);
		tBool Bold();
		void Italic(tBool sItalic);
		tBool Italic();
		void Underline(tBool sUnderline);
		tBool Underline();
		void Strike(tBool sStrike);
		tBool Strike();

		// Left, center or right on the paragraphs of the selection, or the caret paragraph.
		void Align(tTextAlign sAlign);
		tTextAlign Align();

		// Null when the next character inherits the run under the caret.
		tWordFormat* TypingFormat();
		void ClearTyping();
	};
} // end fo namespace
#endif