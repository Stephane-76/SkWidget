//=============================================================================
// SkComboBox
/**
 * @page SkComboBox
 * @par
 * @par Drop-down list. The field shows the selected item; a click, Enter or
 * Space opens a popup menu with every item. Up/Down change the selection
 * while the field is closed. Items are tMenuItem (label and optional object).
 */
//=============================================================================
#ifndef SkComboBox_hpp
#define SkComboBox_hpp

#include "SkButton.hpp"
#include "SkSignal.hpp"

using namespace SkRoot;

namespace SkUI {

	class tComboBox : public tButton {
	protected:
		virtual tString InternalClass() override;
		// svg-dropdown="key" is the marker drawn on the right.
		void ReadSvg(tXmlNode* sNode) override;
		// The popup opens with the selected item highlighted.
		void onMenuOpen(tMenu* sMenu) override;
		// The text keeps clear of the drop-down marker on the right.
		SkRect TextRect() override;
	private:
		tInt			m_Select;
		// Shown when nothing is selected. The XML "text" attribute.
		tString			m_Placeholder;
		// Resource key of the marker drawn on the right. Empty draws nothing.
		tString			m_SvgDropDown;

		// Side of the marker square, in device pixels. Zero without marker.
		SkScalar MarkerSize();
		// Index of a choosable item, -1 when absent.
		tInt IndexOf(tMenuItem* sItem);
		// Appends the choosable items under sParent, depth first.
		static void Leaves(std::vector<tMenuItem*>& sLeaves, tMenuItem* sParent);
		// Updates the field text, repaints, then emits SelectionChanged.
		void Changed();
	public:
		// Emitted when the selection changes: index and item (nullptr for -1).
		tSignal<tComboBox*, tInt, tMenuItem*> SelectionChanged;

		tComboBox();
		tComboBox(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tComboBox();

		// Items ==================================================================
		// Appends an item. Ownership of sObject passes to the item.
		tMenuItem* AddItem(tString sLabel, tVirtualClass* sObject);
		tMenuItem* Item(tInt sIndex);
		tSize Count();
		// Removes every item and clears the selection, without emitting SelectionChanged.
		// Do not call it while the popup is open, or from the handler of this combo.
		void ClearItems();
		// Index of the first item with this label, -1 when absent.
		tInt IndexOf(tString sLabel);

		// Selection ==============================================================
		// -1 clears the selection and shows the placeholder.
		void Select(tInt sIndex);
		tInt Select();
		tMenuItem* SelectedItem();
		// Label of the selected item, empty when none.
		tString SelectedLabel();

		void Placeholder(tString sText);
		tString Placeholder();

		void SvgDropDown(tString sKey);
		tString SvgDropDown();

		// <combobox id class w h text svg-dropdown select menu-class menu-w menu-max>
		//     <item text="..."/> ...
		// </combobox>
		// "text" is the placeholder, "select" the initial index.
		void ReadXML(tXmlNode* sNode) override;
		void Properties(vector<tPropertyDesc>& sList) override;
		tBool PropertyText(const tChar* sName, tString& sValue) override;
		tBool SetPropertyText(const tChar* sName, const tString& sValue) override;

		void onPaint(SkCanvas* sCanvas) override;
		tBool onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) override;
	};

} // end of namespace SkUI

#endif
