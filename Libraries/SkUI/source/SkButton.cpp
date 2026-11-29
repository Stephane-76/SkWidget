//=============================================================================
// SkButton Element Button
/**
 * @page SkButton
 * @par
 * @par SkButton defines the basic element of the user interface
 */
 //! Class ancestor of all classes
//=============================================================================
#include "../include/SkButton.hpp"
#include "../include/SkModal.hpp"
#include "../include/SkPopup.hpp"
#include "../include/SkWidgetFactory.hpp"
#include "../include/SkWindow.hpp"

#include <cstdlib>
#include <string>

#define USE_PATH
namespace SkUI {
    tVisitorButton::tVisitorButton() : tVisitor() {}
    
    void tVisitorButton::onClick(tWidget* sSender) {}

    tButton::tButton() : tLabel() , m_SvgKey(""), m_MenuRoot(nullptr), m_Popup(nullptr), m_OverlayOpen(false), m_PressInside(false) {
    }

    tButton::tButton(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) :
        tLabel(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable), m_SvgKey(""), m_MenuRoot(nullptr), m_Popup(nullptr), m_OverlayOpen(false), m_PressInside(false) {}

    tButton::~tButton() {
        if (m_MenuRoot != nullptr) {
            delete(m_MenuRoot);
        }
    }
    
    tString tButton::InternalClass() {   return("button");  }

    tMenuApp::tMenuApp() : tButton() {}

    tMenuApp::tMenuApp(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) :
        tButton(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable) {}

    tString tMenuApp::InternalClass() { return("menuapp"); }

    void tButton::ReadSvg(tXmlNode* sNode) {
        tString wKey = sNode->AttributeString("svg-icon");
        if (wKey != "") {
            SvgKey(wKey);
        }
    }

    void tButton::onMenuOpen(tMenu* sMenu) {}

    void tButton::onPopupOpen(tPopup* sPopup) { (void)sPopup; }

    void tButton::Visitor(tVisitorButton* sVisitor) { tWidget::Visitor(sVisitor); }
    tVisitorButton* tButton::Visitor() { return(dynamic_cast<tVisitorButton*>(m_Visitor)); }

    void tButton::Click() {
        tVisitorButton* wVisitor = Visitor();
        if (wVisitor != nullptr) {
            wVisitor->onClick(this);
        }
        Clicked.Emit(this);
        if (HasMenu()) {
            OpenMenu();
        }
        tPopup* wPopup = Popup();
        if (wPopup != nullptr) {
            onPopupOpen(wPopup);
            // Set before Open: the modal takes the focus and asks for the resting style.
            m_OverlayOpen = true;
            if (!wPopup->Open(this)) {
                m_OverlayOpen = false;
            }
        }
        if (m_CloseAction != "") {
            // The nearest modal above the button decides whether it closes.
            for (tWidget* wAncestor = Parent(); wAncestor != nullptr; wAncestor = wAncestor->Parent()) {
                tModal* wModal = dynamic_cast<tModal*>(wAncestor);
                if (wModal != nullptr) {
                    wModal->Close(m_CloseAction);
                    break;
                }
            }
        }
    }

    void tButton::CloseAction(tString sAction) { m_CloseAction = sAction; }
    tString tButton::CloseAction() { return(m_CloseAction); }

    // Popup ===================================================================
    void tButton::Popup(tPopup* sPopup) {
        if ((m_Popup != nullptr) && (m_Popup != sPopup)) {
            DeleteChildren(m_Popup);
            delete(m_Popup);
        }
        m_Popup = sPopup;
        if ((m_Popup != nullptr) && (m_Popup->Parent() != this)) {
            // Hidden under the button until Open moves it to the root.
            m_Popup->Visible(false);
            AddChildren(m_Popup);
        }
    }

    void tButton::PopupId(tString sId) { m_PopupId = sId; }

    tPopup* tButton::Popup() {
        if (m_Popup != nullptr) {
            return(m_Popup);
        }
        if (m_PopupId == "") {
            return(nullptr);
        }
        tWidget* wRoot = Window()->Root();
        if (wRoot == nullptr) {
            return(nullptr);
        }
        return(dynamic_cast<tPopup*>(wRoot->Find(m_PopupId)));
    }

    // Popup menu ==============================================================
    tMenuItem* tButton::MenuItems() {
        if (m_MenuRoot == nullptr) {
            m_MenuRoot = new tMenuItem();
        }
        return(m_MenuRoot);
    }

    tBool tButton::HasMenu() { return((m_MenuRoot != nullptr) && (m_MenuRoot->Count() > 0)); }

    void tButton::MenuClass(tString sClass) { m_MenuClass = sClass; }
    void tButton::MenuId(tString sId) { m_MenuId = sId; }
    void tButton::MenuSvgSubMenu(tString sKey) { m_MenuSvgSubMenu = sKey; }
    void tButton::MenuWidth(tUnitCss sWidth) { m_MenuWidth = sWidth; }
    void tButton::MenuMaxItems(tInt sCount) { m_MenuMaxItems = (sCount > 0) ? sCount : 0; }
    tInt tButton::MenuMaxItems() { return(m_MenuMaxItems); }

    void tButton::OpenMenu() {
        tWindow* wWindow = Window();
        // AbsolutePaddingRect is already in unzoomed pixels; Width() is not.
        SkRect wRect = AbsolutePaddingRect();
        tUnitCss wWidth = m_MenuWidth;
        if (wWidth.Pixels() <= 0) {
            wWidth = tUnitCss(Width() / Zoom(), tUnitMetrics::pixels);
        }
        // The root refuses a second child with the same id: give the popup a unique one.
        tString wMenuId = m_MenuId;
        if (wMenuId == "") {
            wMenuId = Id() + ".Menu";
        }
        tMenu* wMenu = new tMenu(wMenuId,
            tDisplay::Absolute,
            tUnitCss(wRect.left(), tUnitMetrics::pixels),
            tUnitCss(wRect.bottom(), tUnitMetrics::pixels),
            wWidth,
            tUnitCss(0, tUnitMetrics::pixels), // Height comes from the items.
            true);
        wMenu->Movable(false);
        if (m_MenuClass != "") {
            wMenu->SubClass(m_MenuClass);
        }
        wMenu->SvgSubMenu(m_MenuSvgSubMenu);
        wMenu->MaxItems(m_MenuMaxItems);
        // The button keeps the items; the menu only borrows them while open.
        wMenu->AssignMenuItem(m_MenuRoot->MenuItemVector());
        // The menu is a modal closed before this button can be deleted.
        wMenu->ItemActivated.Connect([this](tMenu*, tMenuItem* sItem) {
            MenuItemActivated.Emit(this, sItem);
        });
        onMenuOpen(wMenu);
        // Set before OpenModal: focusing the menu would otherwise clear :active.
        m_OverlayOpen = true;
        if (!wWindow->OpenModal(wMenu)) {
            m_OverlayOpen = false;
            delete(wMenu);
        }
    }

    void tButton::Properties(vector<tPropertyDesc>& sList) {
        tLabel::Properties(sList);
        AddProperty(sList, "svg-icon", "Content", tPropertyKind::Text);
        AddProperty(sList, "close", "Content", tPropertyKind::Text);
        AddProperty(sList, "popup", "Content", tPropertyKind::Text);
    }

    tBool tButton::PropertyText(const tChar* sName, tString& sValue) {
        if (tLabel::PropertyText(sName, sValue)) {
            return true;
        }
        tString wName = (sName != nullptr) ? tString(sName) : tString();
        if (wName == "svg-icon") { sValue = m_SvgKey; return true; }
        if (wName == "close") { sValue = m_CloseAction; return true; }
        if (wName == "popup") { sValue = m_PopupId; return true; }
        if (wName == "menu-class") { sValue = m_MenuClass; return true; }
        if (wName == "menu-w") { sValue = m_MenuWidth.Str(); return true; }
        if (wName == "menu-max") { sValue = std::to_string(m_MenuMaxItems); return true; }
        return false;
    }

    tBool tButton::SetPropertyText(const tChar* sName, const tString& sValue) {
        tString wName = (sName != nullptr) ? tString(sName) : tString();
        if (wName == "svg-icon") { SvgKey(sValue); Invalidate(); return true; }
        if (wName == "close") { CloseAction(sValue); return true; }
        if (wName == "popup") { PopupId(sValue); return true; }
        if (wName == "menu-class") { MenuClass(sValue); return true; }
        if (wName == "menu-w") {
            // UnitFromText returns none for "" and auto for "auto".
            MenuWidth(UnitFromText(sValue.c_str()));
            return true;
        }
        if (wName == "menu-max") {
            MenuMaxItems((sValue == "") ? 0 : std::atoi(sValue.c_str()));
            return true;
        }
        return tLabel::SetPropertyText(sName, sValue);
    }

    void tButton::ReadXML(tXmlNode* sNode) {
        tLabel::ReadXML(sNode);
        CloseAction(sNode->AttributeString("close"));
        PopupId(sNode->AttributeString("popup"));
        for (tXmlNode* wChild = sNode->FirstChild(); wChild != nullptr; wChild = wChild->Next()) {
            if (wChild->Name() == "popup") {
                // Any content goes: the popup is built by the factory like a top-level widget.
                tPopup* wPopup = dynamic_cast<tPopup*>(tWidgetFactory::ReadWidget(wChild));
                if (wPopup != nullptr) {
                    Popup(wPopup);
                }
                continue;
            }
            if (wChild->Name() != "menu") {
                continue;
            }
            MenuId(wChild->AttributeString("id"));
            MenuClass(wChild->AttributeString("class"));
            MenuSvgSubMenu(wChild->AttributeString("submenu-svg"));
            MenuWidth(tWidget::UnitFromText(wChild->Attribute("width")));
            MenuItems()->ReadXML(wChild);
        }
    }

    tBool tButton::XmlChildrenConsumed() { return true; }

    void tButton::SvgKey(tString sSvgKey) { m_SvgKey = sSvgKey; }
    tString tButton::SvgKey() { return(m_SvgKey); }

    SkRect tButton::IconRect() {
        if (m_SvgKey == "") {
            return SkRect::MakeEmpty();
        }
        SkRect wContent = PaddingRect();
        SkScalar wSide = wContent.height();
        if (wSide > wContent.width()) {
            wSide = wContent.width();
        }
        if (wSide < 1) {
            wSide = 1;
        }
        // A hair of air keeps a full-bleed glyph off the border.
        wSide *= 0.84f;
        return SkRect::MakeXYWH(wContent.fLeft, wContent.centerY() - wSide * 0.5f, wSide, wSide);
    }

    SkRect tButton::TextRect() {
        SkRect wRect = PaddingRect();
        SkRect wIcon = IconRect();
        if (wIcon.isEmpty()) {
            return(wRect);
        }
        wRect.fLeft = wIcon.fRight + 4;
        if (wRect.fLeft > wRect.fRight) {
            wRect.fLeft = wRect.fRight;
        }
        return(wRect);
    }

    // A menu or a popup opens on the press. A plain button waits for the release.
    tBool tButton::OpensOnPress() {
        return HasMenu() || (Popup() != nullptr);
    }

    tBool tButton::onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) {
        tLabel::onMouseDown(sX, sY, sKey);
        Window()->Capture(this);
        if (OpensOnPress()) {
            Click();
        } else {
            m_PressInside = true;
        }
        return(true);
    }

    tBool tButton::onMouseMove(SkScalar sX, SkScalar sY, skui::ModifierKey sKey) {
        tLabel::onMouseMove(sX, sY, sKey);
        // The pressed look follows the pointer: outside, the release will not click.
        if (m_PressInside && HasSpeudoClass("active")) {
            if (m_DelegateCss.PointInMargin(SkPoint{ sX, sY })) {
                ApplyFormat("active");
            } else {
                ApplyFormat(tWidget::RestingFormat());
            }
        }
        return(true);
    }
    
    tString tButton::RestingFormat() {
        // Menu and popup stay open after the click. The pressed look remains
        // until the overlay closes and focus returns to this button.
        if (m_OverlayOpen && HasSpeudoClass("active")) {
            return("active");
        }
        return(tWidget::RestingFormat());
    }

    void tButton::onGetFocus() {
        // CloseModal gives the focus back here once the menu or popup is gone.
        m_OverlayOpen = false;
    }

    tBool tButton::onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) {
        tBool wInside = m_DelegateCss.PointInMargin(SkPoint{ sX, sY });
        tBool wArmed = m_PressInside;
        m_PressInside = false;
        tLabel::onMouseUp(sX, sY, sKey);
        Window()->Capture(nullptr);
        // Still over the button: the press counts. Sliding off cancels it.
        if (wArmed && wInside) {
            Click();
        }
        // Mouse-up runs after the overlay opened and would restore :hover.
        if (m_OverlayOpen && HasSpeudoClass("active")) {
            ApplyFormat("active");
        }
        return(true);
    }

    void tButton::onPaint(SkCanvas * sCanvas) {
        tLabel::onPaint(sCanvas);
        SkRect wIcon = IconRect();
        if (!wIcon.isEmpty()) {
            Window()->ResourceRoot()->PaintSvg(m_SvgKey, sCanvas, wIcon);
        }
    }

    tBool tButton::onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) {
        tBool wOk = false;

        if (sState == skui::InputState::kDown) {
            switch (sKey) {
            case  skui::Key::kOK: {
                Click();
                wOk = true;
                break;
            }
            case  skui::Key::kEscape: {
                break;
            }
            case  skui::Key::kDown: {
                break;
            }
            case  skui::Key::kUp: {
                break;
            }
            case skui::Key::kRight: {
                break;
            }
            case skui::Key::kLeft: {
                break;
            }
            default: break;
            }
        }
        return(wOk);
    }



}; // end of name space SkUI