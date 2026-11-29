//=============================================================================
// SKWidget Menu
/**
 * @page Menu
 * @par
 * @par SkMenu for menu managment
 */
 //=============================================================================
#ifndef SkMenu_hpp
#define SkMenu_hpp

#include "SkWidget.hpp"
#include "SkDelegateText.hpp"
#include "SkFormatCss.hpp"
#include "SkSignal.hpp"

#include <SkApplication.hpp>


using namespace SkRoot;

namespace SkUI {


	// List Box Item ==========================================================
	class tMenuItem : public tClass {
	private:
		// User data attached to the item. Owned: deleted with the item.
		tVirtualClass* m_Object;
		tString			m_Label;
		// Resource key drawn at the left of the row. Empty draws nothing.
		tString			m_Svg;
	public:
		typedef vector<tMenuItem*> SkMenuItemVector;
	private:
		SkMenuItemVector m_ItemVector;
	public:
		tMenuItem();
		// sObject may be nullptr. The item takes ownership and deletes it in its destructor.
		tMenuItem(tString sLabel, tVirtualClass* sObject);
		virtual ~tMenuItem();

		tString Label();
		// Resource key drawn at the left of the row. Empty draws nothing.
		void Svg(tString sKey);
		tString Svg();
		// Attached object, nullptr when none. Use dynamic_cast to recover the concrete type.
		tVirtualClass* Object();

		// Appends a child item (submenu entry). Ownership of sObject passes to the new item.
		tMenuItem* AddItem(tString sLabel, tVirtualClass* sObject);
		tMenuItem* MenuItem(tInt sIndex);

		// Adds one child per <item text="..."> element of sNode, recursively.
		void ReadXML(tXmlNode* sNode);

		SkMenuItemVector* MenuItemVector();

		tSize Count();
	};

	class tMenu;
	// Visitor Menu =======================================================
	class tVisitorMenu : public tVisitor {
	protected:
		tDelegateCss   m_DelegateCss;
		tDelegateText  m_DelegateText;
	private:
		friend class tMenu;
		SkScalar GetItemSize(tMenu* sSender, tMenuItem* sMenuItem, tTypeSelect sTypeSelect);
		// Label advance plus the item chrome, in device pixels. Used for the intrinsic width.
		SkScalar GetItemWidth(tMenu* sSender, tMenuItem* sMenuItem);
		void Paint(tMenu* sSender, tMenuItem* sMenuItem, SkCanvas* sCanvas, SkRect sRect, tTypeSelect sTypeSelect);
	public:
		tVisitorMenu();

		void SetFormat(tMenu* sSender, tString wSpeudoClass);

		virtual SkScalar onGetItemSize(tMenu* sSender, tMenuItem* sMenuItem, tTypeSelect sTypeSelect);
		virtual void onPrePaint(tMenu* sSender, tMenuItem* sMenuItem, SkCanvas* sCanvas, SkRect sRect, tTypeSelect sTypeSelect);
		// The item paint is not the widget paint. Keep the base overload visible.
		using tVisitor::onPaint;
		virtual void onPaint(tMenu* sSender, tMenuItem* sMenuItem, SkCanvas* sCanvas, SkRect sRect, tTypeSelect sTypeSelect);
		virtual void onItemChange(tMenu* sSender, tMenuItem* sMenuItem);
	};
	// Menu Widget =========================================================
	class tMenu : public tWidget {
	protected:
		virtual tString InternalClass() override;
		// submenu-svg="key" is the marker of an item that opens a submenu.
		void ReadSvg(tXmlNode* sNode) override;
	private:
		tString			m_Text;
		tString			m_SvgSubMenu;

		tMenuItem::SkMenuItemVector m_ItemVector;

		tBool			m_MenuItemOwner;

		tVisitorMenu	m_VisitorDefault;

		// Position Top , Bottom and Select for item
		tInt			m_Top;
		tInt			m_Bottom;
		tInt			m_Select;

		tInt			m_FirstTime;

		// Most items shown at once by a popup, 0 for no limit. A longer list scrolls.
		tInt			m_MaxItems = 0;
		// Pixel remainder of a trackpad or Magic Mouse scroll, shorter than one row.
		SkScalar		m_WheelCarry = 0;

		tInt ReturnPosMouse(SkRect& sRect, SkScalar sX, SkScalar sY);

		// Height of the items from sFrom up to, not including, sTo, in device pixels.
		SkScalar ItemsHeight(tInt sFrom, tInt sTo);
		// First item that can be at the top when the list is scrolled to its end.
		tInt MaxTop();
		// Scrolls the minimum that shows the highlighted item.
		// Not named EnsureVisible: that would hide tWidget::EnsureVisible(tWidget*).
		void EnsureSelectVisible();
		void PaintScrollThumb(SkCanvas* sCanvas);

		tVisitorMenu* GetVisitor();

		// Single path for a highlight change: updates m_Select, then notifies.
		void Select(tInt sIndex);
		// Visitor onItemChange then ItemChanged. No-op when the index has no item.
		void NotifySelection();
		// Emits ItemActivated for the highlighted item when it is a leaf (no submenu).
		void Activate();
		// Closes this menu and every parent menu above it in the modal stack.
		void CloseMenus();
		// True when this menu is the current modal (opened by OpenModal), false for an inline <menu>.
		tBool IsPopup();
	public:
		// Emitted when the highlighted item changes, after the visitor's onItemChange.
		tSignal<tMenu*, tMenuItem*> ItemChanged;
		// Emitted when a leaf item is chosen (click or Enter), before the menu closes.
		// Submenus forward their activations here, so connecting the root menu is enough.
		tSignal<tMenu*, tMenuItem*> ItemActivated;

		tMenu();
		tMenu(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tMenu();

		// Typed visitor. Hides tWidget::Visitor so a foreign visitor class is a compile error.
		void Visitor(tVisitorMenu* sVisitor);
		tVisitorMenu* Visitor();

		void SvgSubMenu(tString sSvgSubMenu);
		tString SvgSubMenu();

		void AssignMenuItem(tMenuItem::SkMenuItemVector* sMenuItemVector);

		// Limits the popup to this many items, the others are reached by scrolling (wheel, Up, Down).
		// Set it before the menu is opened. 0 shows every item.
		void MaxItems(tInt sCount);
		tInt MaxItems();

		void OpenSubMenu(tMenuItem* sMenuItem, SkPoint sPoint);

		tBool ExecuteSelect();

		tMenuItem* AddItem(tString sLabel, tVirtualClass* sObject);
		tMenuItem* MenuItem(tInt sIndex);

		// Highlights an item from code (ItemChanged is emitted). Out of range is ignored.
		void SelectIndex(tInt sIndex);
		tInt SelectIndex();
		
		SkRect RectMenuItem(tInt sIndex);

		tSize Count();

		SkScalar MenuHeight();

		void onInit();

		// <menu id class w submenu-svg><item text>...</item></menu>
		// Inside a <button> the button reads it as its popup; elsewhere it is an inline menu.
		void ReadXML(tXmlNode* sNode) override;
		tBool XmlChildrenConsumed() override;

		// Natural size of the item column: widest label by the sum of item heights.
		// Lets a layout (block, inline, flex) size an inline <menu> without w/h.
		void IntrinsicText(SkScalar& sWidth, SkScalar& sHeight) override;

		virtual void ApplyFormat() override;


		virtual tBool onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
		virtual tBool onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
		virtual tBool onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;

		virtual tBool onMouseWheel(SkScalar sDelta, skui::ModifierKey sModifierKey) override;
		// Pixel scroll (trackpad, Magic Mouse). A wheel notch stays on onMouseWheel.
		virtual tBool onMouseScroll(SkScalar sDeltaX, SkScalar sDeltaY, tBool sPixels, tScrollPhase sPhase, skui::ModifierKey sModifierKey) override;

		virtual tBool onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) override;

		virtual void onPrePaint(SkCanvas* sCanvas) override;

		virtual void onPaint(SkCanvas* sCanvas) override;
	};
} // end of namespace SkUI

#endif


