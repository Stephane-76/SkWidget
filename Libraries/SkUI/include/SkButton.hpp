//=============================================================================
// SkButton Element Button
/**
 * @page SkButton
 * @par
 * @par SkButton defines the basic element of the user interface
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkButton_hpp
#define SkButton_hpp

#include "SkLabel.hpp"
#include "SkMenu.hpp"
#include "SkSignal.hpp"

using namespace SkRoot;

namespace SkUI {

	class tPopup;

	class tVisitorButton : public tVisitor {
		public:
			tVisitorButton();
			virtual void onClick(tWidget* sSender);
	};

	class tButton : public tLabel {
	protected:
		virtual tString InternalClass() override;
		// svg-icon="key" is the glyph drawn on the left of the label.
		void ReadSvg(tXmlNode* sNode) override;
		// Called with the popup menu just before it opens. Default does nothing.
		virtual void onMenuOpen(tMenu* sMenu);
		// Called with the anchored popup just before it opens. Default does nothing.
		virtual void onPopupOpen(tPopup* sPopup);
	private:
		tString			m_SvgKey;

		// Optional popup menu, read from a <menu> child element. Null when absent.
		tMenuItem*		m_MenuRoot;
		tString			m_MenuId;
		tString			m_MenuClass;
		tString			m_MenuSvgSubMenu;
		tUnitCss		m_MenuWidth;
		// Items shown at once by the popup menu, 0 for all. See tMenu::MaxItems.
		tInt			m_MenuMaxItems = 0;

		// XML attribute close="action": a click closes the enclosing tModal with it.
		tString			m_CloseAction;

		// Optional popup: a <popup> child (owned, hidden here) or popup="id" declared elsewhere.
		tPopup*			m_Popup;
		tString			m_PopupId;
		// True from the moment the menu or popup opens until this button is focused again.
		// RestingFormat stays on :active for that whole time.
		tBool			m_OverlayOpen;
		// Plain button: the press started here. Click runs on release, and only
		// while the pointer is still inside. A menu or a popup opens on press.
		tBool			m_PressInside;

		// Builds a modal tMenu under the button from m_MenuRoot.
		void OpenMenu();
		// Square on the left of the padding box. Empty when there is no icon.
		SkRect IconRect();
	public:
		// Activation: visitor, Clicked, then the popup menu, the popup or the modal close.
		// Mouse, Enter and a modal's default button share this path.
		void Click();
		// Emitted on activation, after the visitor's onClick.
		tSignal<tButton*> Clicked;
		// Emitted when a leaf of the popup menu is chosen. Submenu leaves included.
		tSignal<tButton*, tMenuItem*> MenuItemActivated;

		tButton();
		tButton(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);

		virtual ~tButton();

		// Typed visitor. Hides tWidget::Visitor so a foreign visitor class is a compile error.
		void Visitor(tVisitorButton* sVisitor);
		tVisitorButton* Visitor();

		void SvgKey(tString sSvgKey);
		tString SvgKey();

		// The label starts after the icon, so a centered caption does not cross it.
		SkRect TextRect() override;

		// Action sent to the enclosing tModal on click. Empty: the button does not close it.
		void CloseAction(tString sAction);
		tString CloseAction();

		// Popup ===================================================================
		// Popup opened under the button on click. Adopted as a hidden child.
		void Popup(tPopup* sPopup);
		// Id of a popup declared elsewhere in the tree, looked up at click time.
		void PopupId(tString sId);
		// The child popup, else the one found by id from the root. Null when none.
		tPopup* Popup();

		// Popup menu ==============================================================
		// Root of the popup menu, created on first call. AddItem on it builds the menu from code.
		tMenuItem* MenuItems();
		tBool HasMenu();
		// CSS class and id given to the tMenu when it opens.
		void MenuClass(tString sClass);
		void MenuId(tString sId);
		tString MenuId() { return m_MenuId; }
		// Resource key of the submenu marker. Empty draws nothing.
		void MenuSvgSubMenu(tString sKey);
		tString MenuSvgSubMenu() { return m_MenuSvgSubMenu; }
		// Width of the popup. A zero width uses the button width.
		void MenuWidth(tUnitCss sWidth);
		// A menu with more items than this scrolls. 0 (the default) shows them all.
		void MenuMaxItems(tInt sCount);
		tInt MenuMaxItems();

		// <button ... svg-icon="key" popup="id"><menu id class w submenu-svg><item text>...</item></menu><popup .../></button>
		void ReadXML(tXmlNode* sNode) override;
		void Properties(vector<tPropertyDesc>& sList) override;
		tBool PropertyText(const tChar* sName, tString& sValue) override;
		tBool SetPropertyText(const tChar* sName, const tString& sValue) override;
		tBool XmlChildrenConsumed() override;

		tString RestingFormat() override;
		void onGetFocus() override;

		// True when this button opens a menu or a popup on the press.
		tBool OpensOnPress();

		tBool onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) override;
		tBool onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) override;
		tBool onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) override;

		virtual void onPaint(SkCanvas* sCanvas) override;

		virtual tBool onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) override;
	};

	// Application menu. On macOS its items fill the system application menu.
	// On Linux and in the browser it is drawn like any other menu title.
	class tMenuApp : public tButton {
	protected:
		virtual tString InternalClass() override;
	public:
		tMenuApp();
		tMenuApp(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);
	};



} // end of namespace SkUI

#endif
