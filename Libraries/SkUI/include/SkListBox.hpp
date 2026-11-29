//=============================================================================
// SKWidget List
/**
 * @page SkList
 * @par
 * @par SkList for managment
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkListBox_hpp
#define SkListBox_hpp

#include "SkWidget.hpp"
#include "SkDelegateText.hpp"
#include "SkFormatCss.hpp"
#include "SkScrollBar.hpp"
#include "SkSignal.hpp"
#include <SkApplication.hpp>

#include <chrono>
#include <vector>


using namespace SkRoot;

namespace SkUI {


	// List Box Item ==========================================================
	class tListBoxItem : public tClass {
	private:
		tString			m_Label;
		// Resource key drawn at the left of the row. Empty draws nothing.
		tString			m_Svg;
		// Virtual Object Owner
		tVirtualClass* m_Object;
	public:
		tListBoxItem();
		tListBoxItem(tString sLabel,tVirtualClass* sObject);
		virtual ~tListBoxItem();

		tString Label();
		void Label(tString sLabel) { m_Label = sLabel; }
		// svg="key" on an <item>, or set from code. The key is a file in the svg folder.
		void Svg(tString sKey);
		tString Svg();
		tVirtualClass* Object();
	};
	typedef vector<tListBoxItem*> SkVectorLixBoxItem;

	class tListBox;
	// Visitor ListBox =======================================================
	class tVisitorListBox : public tVisitor {
	protected:
		tDelegateCss   m_DelegateCss;
		tDelegateText  m_DelegateText;
	private:
		friend class tListBox;
		SkScalar GetItemSize(tListBox* sSender, tListBoxItem* sListBoxItem, tTypeSelect sTypeSelect);
		void Paint(tListBox* sSender, tListBoxItem* sListBoxItem, SkCanvas* sCanvas, SkRect sRect, tTypeSelect sTypeSelect);
	public:
		tVisitorListBox();

		void SetFormat(tListBox* sSender,tString wSpeudoClass);

		virtual SkScalar onGetItemSize(tListBox* sSender, tListBoxItem* sListBoxItem, tTypeSelect sTypeSelect);
		virtual void onPrePaint(tListBox* sSender, tListBoxItem* sListBoxItem, SkCanvas* sCanvas, SkRect sRect, tTypeSelect sTypeSelect);
		// The item paint is not the widget paint. Keep the base overload visible.
		using tVisitor::onPaint;
		virtual void onPaint(tListBox* sSender, tListBoxItem* sListBoxItem, SkCanvas* sCanvas, SkRect sRect, tTypeSelect sTypeSelect);
		virtual void onItemChange(tListBox* sSender, tListBoxItem* sListBoxItem);
	};
	// ListBox Widget =========================================================
	class tListBox : public tWidget {
	protected:
		virtual tString InternalClass() override;
	private:
		tString			m_Text;

		SkVectorLixBoxItem m_ListBoxItem;

		tVisitorListBox	m_VisitorDefault;

		// Position Top , Bottom and Select for item
		tInt			m_Top;
		tInt			m_Bottom;
		tInt			m_Select;
		// Highlighted rows besides m_Select, used when m_Multi is on.
		std::vector<tInt> m_Extra;
		// Command-click toggles a row, Shift-click selects the range. Off: one row, as before.
		bool			m_Multi;

		SkScalar        m_ScrollHorzPosition;
		SkScalar		m_ScrollHorzSize;

		//! Widget Vertical ScrollBar
		tScrollBar* m_VertScrollBar;
		//! Widget Horizontal ScrollBar
		tScrollBar* m_HorzScrollBar;

		tInt ReturnPosMouse(SkRect &sRect, SkScalar sX, SkScalar sY);

		tVisitorListBox* GetVisitor();

		// Single path for a selection change: updates m_Select, then notifies.
		void Select(tInt sIndex);
		// Command-click: the row joins or leaves the highlight. The clicked row becomes the primary.
		void ToggleIndex(tInt sIndex);
		// Shift-click: every row from the primary through sIndex, which becomes the primary.
		void SelectRange(tInt sIndex);
		// Visitor onItemChange then ItemChanged. No-op when the index has no item.
		void NotifySelection();
		// Emits ItemActivated for the selected item, if any.
		void Activate();

		// Double-click detection: previous press index and time.
		tInt m_LastClickIndex;
		std::chrono::steady_clock::time_point m_LastClickTime;

		tInt GetTopByBottom(tInt sPosition);

		SkRect ClientPadding();
		// Fit a bar inside the list border. The dock slot is the padding box, which is the wrong size.
		void PlaceScrollBars();
	public:
		// Emitted when the selected item changes, after the visitor's onItemChange.
		tSignal<tListBox*, tListBoxItem*> ItemChanged;
		// Emitted on double-click or Enter on the selected item.
		tSignal<tListBox*, tListBoxItem*> ItemActivated;
		// Emitted for each visible row, after its background. sRect is the row content.
		// When the item Svg() is set, the label starts after a square of that height
		// on the left: that square is where a slot paints the image.
		tSignal<tListBox*, tListBoxItem*, SkCanvas*, SkRect> ItemPaint;

		tListBox();
		tListBox(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tListBox();

		// Typed visitor. Hides tWidget::Visitor so a foreign visitor class is a compile error.
		void Visitor(tVisitorListBox* sVisitor);
		tVisitorListBox* Visitor();

		void AddItem(tString sLabel, tVirtualClass* sObject);

		// Removes every item and the highlight. ItemChanged is not emitted. Do not call it from
		// a handler of this list: the item that raised the signal is deleted.
		void ClearItems();
		tInt ItemCount();

		// Highlights an item. Out of range is ignored. ItemChanged is emitted.
		void SelectIndex(tInt sIndex);
		tInt SelectIndex();
		// Turns range and toggle clicks on. Off by default, so the other lists stay single.
		void Multi(bool sOn) { m_Multi = sOn; }
		bool Multi() const { return m_Multi; }
		// Highlighted rows, the primary first. 0 when nothing is highlighted.
		tInt SelectionCount();
		tInt SelectionAt(tInt sAt);
		// Sets the highlight without emitting ItemChanged. sPrimary is SelectIndex().
		void SetHighlighted(const std::vector<tInt>& sIndices, tInt sPrimary);
		// Scrolls so the highlighted item is inside the page.
		void RevealSelect();

		void ReadXML(tXmlNode* sNode) override;
		tBool XmlChildrenConsumed() override;
		tListBoxItem* ListBoxItem(tInt sIndex);

		void AddHorzScrollBar();
		void AddVertScrollBar();

		void SetScrollBar();

		void ScrollHorzPosition(SkScalar sValue);
		SkScalar ScrollHorzPosition();
		
		void ScrollHorzSize(SkScalar sValue);
		SkScalar ScrollHorzSize();

		virtual void ApplyFormat() override;

		virtual tBool onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;

		virtual tBool onMouseWheel(SkScalar sDelta, skui::ModifierKey sModifierKey) override;

		virtual tBool onChar(SkUnichar sChar, skui::ModifierKey sModifierKey) override;

		virtual tBool onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) override;

		tBool onResize(SkScalar sWidth, SkScalar sHeight) override;

		void onScrollVertical(tWidget* sSender, SkScalar& sPosition) override;
		void onScrollHorizontal(tWidget* sSender, SkScalar& sPosition) override;

		virtual void onPrePaint(SkCanvas* sCanvas) override;

		virtual void onPaint(SkCanvas* sCanvas) override;
	};
} // end of namespace SkUI

#endif


