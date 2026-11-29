
//=============================================================================
// SKWidget Text Editor
/**
 * @page SkTextEditor
 * @par
 * @par SkTextEditor for modify Text
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkTextEditor_hpp
#define SkTextEditor_hpp

#include "SkWidget.hpp"
#include "SkSignal.hpp"
#include <SkWordRender.hpp>

using namespace SkRoot;

using namespace SkWord;

namespace SkWord { class tkWordApi; }

namespace SkUI {

	class tTextEditor : public tWidget {
	protected:
		virtual tString InternalClass() override;
	private:
		tWordProcess m_WordProcess;
		tRenderWordProcess* m_RenderWordProcess;
		tWordFormat* m_WordFormat;
		tkWordApi*	  m_Api;
		t16String	  m_Text;
		// Once the toolbar sets a face, CSS hover must not put the CSS face back.
		tBool		  m_FontLocked;

		// Name and size come from CSS until the toolbar locks the face.
		void ApplyEditorFont();
		void NotifyCaret();
	public:
		tTextEditor();
		tTextEditor(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);

		virtual ~tTextEditor();


		void Text(t16String sText,tWordFormat* sWordFormat=nullptr);
		t16String Text();

		// Face of the runs that still use the editor default. Not the selection.
		// A focus rule rebuilds that face; call this again after the editor is focused.
		void ReplaceFormat(tString sName, tUnitCss sSize, SkColor sColor, tFontStyle sStyle, tInt sWeight, tBool sUnderline, tBool sStrike);

		// Word API owned by this editor. Formatting commands go through it.
		tkWordApi* WordApi();

		// Where the caret stands, line and column, both from 1. A line ends at a
		// Return: a wrapped line still counts as one. A tab counts as one column.
		// False when the editor has no caret; sLine and sColumn are then unchanged.
		tBool CaretPosition(tInt& sLine, tInt& sColumn);

		// Toolbar. Each call restyles the selection through the Word API.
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
		// Paragraph alignment of the selection, or of the caret paragraph.
		void Align(tTextAlign sAlign);
		tTextAlign Align();

		// Fired after the caret or the selection moves. The toolbar reads the face, the size and the paragraph align.
		tSignal<tTextEditor*> CaretMoved;
		// Fired when a single-line editor takes Enter, and when the editor loses the focus.
		tSignal<tTextEditor*> EditingFinished;

		// Default false: Return is ignored. Pass true for a multi-line editor.
		// XML: multiline="true".
		void AllowReturn(tBool sAllow);
		// Default false: Tab moves the focus to the next field.
		// True: the editor keeps Tab and inserts a tab character. The tab runs
		// up to the next tab stop. Shift+Tab is then ignored.
		// XML: tab="true".
		void AllowTab(tBool sAllow);
		tBool AllowTab();
		// Default false: lines do not wrap. The editor scrolls horizontally.
		// Independent from multiline. XML: wrap="true".
		void Wrap(tBool sWrap);

		void ReadXML(tXmlNode* sNode) override;
		void Properties(vector<tPropertyDesc>& sList) override;
		tBool PropertyText(const tChar* sName, tString& sValue) override;
		tBool SetPropertyText(const tChar* sName, const tString& sValue) override;

		void IntrinsicText(SkScalar& sWidth, SkScalar& sHeight) override;

		void ApplyFormat() override;
		void ApplyFormat(tString sKey, tBool sInvalidate = true) override;

		// Event
		virtual void onGetFocus() override;
		virtual void onLoseFocus() override;

		tBool onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) override;
		tBool onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
		tBool onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
		
		tBool onMouseWheel(SkScalar sDelta, skui::ModifierKey sModifierKey) override;
		tBool onMouseScroll(SkScalar sDeltaX, SkScalar sDeltaY, tBool sPixels, tScrollPhase sPhase, skui::ModifierKey sModifierKey) override;

		// Scrolls the text during a drag selection outside the editor.
		void onTimer() override;

		tBool onChar(SkUnichar  sChar, skui::ModifierKey sModifierKey) override;

		tBool onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) override;

		void onPaint(SkCanvas* sCanvas) override;
		
		tBool onResize(SkScalar sWidth, SkScalar sHeight) override;
	};



} // end of namespace SkUI

#endif


