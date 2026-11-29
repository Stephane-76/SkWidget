//=============================================================================
// SkFontBox
/**
 * @page SkFontBox
 * @par
 * @par System font families, drawn in their own face.
 * tFontListBox and tFontComboBox share tFontControl for the font manager,
 * the family list and the item paint.
 */
//=============================================================================
#ifndef SkFontBox_hpp
#define SkFontBox_hpp

#include "SkComboBox.hpp"
#include "SkListBox.hpp"
#include "SkPopup.hpp"

using namespace SkRoot;

namespace SkUI {

	// Catalog of the system families and the paint of one name in its face.
	class tFontControl : public tClass {
	protected:
		sk_sp<SkFontMgr> m_FontMgr;

		tFontControl();
		virtual ~tFontControl();

		// One entry per family: the family name, from the first style only.
		tVectorString Families();
	public:
		// sText already has its size, color and rect. The face becomes sName.
		static void DrawFontName(tDelegateText& sText, SkCanvas* sCanvas, tString sName);

		// Selected family. Empty when nothing is selected.
		virtual void FontName(tString sName) = 0;
		virtual tString FontName() = 0;
	};

	// List of every family. Each row is drawn with that face.
	// <fontlistbox id class w h font="Arial"/>
	class tFontListBox : public tListBox, public tFontControl {
	protected:
		virtual tString InternalClass() override;
	private:
		void Fill();
	public:
		tFontListBox();
		tFontListBox(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tFontListBox();

		void FontName(tString sName) override;
		tString FontName() override;

		void ReadXML(tXmlNode* sNode) override;
	};

	// Closed field shows the selected family in its face. A click opens a
	// font listbox under the field. list-h / list-w size that list.
	// <fontcombobox id class w h font="Arial" text="Font" list-h="280px" list-w="220px"/>
	class tFontComboBox : public tComboBox, public tFontControl {
	protected:
		virtual tString InternalClass() override;
		void onPopupOpen(tPopup* sPopup) override;
	private:
		// Drop-down list. Owned by the popup, which the button owns.
		tFontListBox* m_Drop;
		tString       m_Name;
		// Empty list-w uses the field width. Empty list-h is 280px.
		tUnitCss      m_ListWidth;
		tUnitCss      m_ListHeight;

		void Fill();
		void EnsureDrop();
	public:
		tFontComboBox();
		tFontComboBox(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tFontComboBox();

		void FontName(tString sName) override;
		tString FontName() override;
		// A click or Enter in the drop-down picks this family and closes it.
		void ChooseFont(tString sName);
		// Emitted when the chosen family changes.
		tSignal<tFontComboBox*, tString> FontChanged;

		void ReadXML(tXmlNode* sNode) override;
		void onPaint(SkCanvas* sCanvas) override;

		// A combo made from code has no drop-down yet, and tButton opens nothing without one.
		// The drop-down is built on the first press or key, so the click that follows opens it.
		tBool onMouseDown(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) override;
		tBool onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) override;
	};

} // end of namespace SkUI

#endif
