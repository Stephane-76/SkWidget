//=============================================================================
// SkComboBox
/**
 * @page SkComboBox
 * @par
 * @par Drop-down list built on tButton: the button text is the selected item,
 * the button popup menu is the list.
 */
//=============================================================================
#include "../include/SkComboBox.hpp"
#include "../include/SkWindow.hpp"

#include "include/core/SkData.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace SkUI {

namespace {

    // Fallback drop-down marker. A file already stored under this key is left in place.
    void EnsureComboSvg(tResourceRoot* sRoot) {
        static tBool sLoaded = false;
        if (sLoaded || (sRoot == nullptr)) {
            return;
        }
        sLoaded = true;
        const tChar* wSvg =
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"24\" height=\"24\" viewBox=\"0 0 24 24\">"
            "<path d=\"M6 9 L12 15 L18 9\" fill=\"none\" stroke=\"#3C4A59\" stroke-width=\"2.2\" stroke-linecap=\"round\" stroke-linejoin=\"round\"/>"
            "</svg>";
        sRoot->LoadSvgFromData("chevron_down", SkData::MakeWithCopy(wSvg, std::strlen(wSvg)));
    }

}

    tComboBox::tComboBox() : tButton(), m_Select(-1), m_Placeholder(""), m_SvgDropDown("") {
        MenuItemActivated.Connect([this](tButton*, tMenuItem* sItem) { Select(IndexOf(sItem)); });
    }

    tComboBox::tComboBox(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) :
        tButton(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable), m_Select(-1), m_Placeholder(""), m_SvgDropDown("") {
        MenuItemActivated.Connect([this](tButton*, tMenuItem* sItem) { Select(IndexOf(sItem)); });
    }

    tComboBox::~tComboBox() {}

    tString tComboBox::InternalClass() { return("combobox"); }

    void tComboBox::ReadSvg(tXmlNode* sNode) {
        tButton::ReadSvg(sNode);
        tString wKey = sNode->AttributeString("svg-dropdown");
        if (wKey != "") {
            SvgDropDown(wKey);
        }
    }

    // Items ==================================================================
    tMenuItem* tComboBox::AddItem(tString sLabel, tVirtualClass* sObject) {
        return(MenuItems()->AddItem(sLabel, sObject));
    }

    // The choosable items: the leaves of the menu, depth first. Without submenus they are the
    // root items. An item that opens a submenu is a heading, not a choice.
    void tComboBox::Leaves(std::vector<tMenuItem*>& sLeaves, tMenuItem* sParent) {
        for (tSize wIndex = 0; wIndex < sParent->Count(); wIndex++) {
            tMenuItem* wItem = sParent->MenuItem(tInt(wIndex));
            if (wItem->Count() > 0) {
                Leaves(sLeaves, wItem);
            } else {
                sLeaves.push_back(wItem);
            }
        }
    }

    tMenuItem* tComboBox::Item(tInt sIndex) {
        if (!HasMenu() || (sIndex < 0)) {
            return(nullptr);
        }
        std::vector<tMenuItem*> wLeaves;
        Leaves(wLeaves, MenuItems());
        return((sIndex < tInt(wLeaves.size())) ? wLeaves[sIndex] : nullptr);
    }

    tSize tComboBox::Count() {
        if (!HasMenu()) {
            return(0);
        }
        std::vector<tMenuItem*> wLeaves;
        Leaves(wLeaves, MenuItems());
        return(wLeaves.size());
    }

    void tComboBox::ClearItems() {
        if (HasMenu()) {
            tMenuItem::SkMenuItemVector* wItems = MenuItems()->MenuItemVector();
            for (tMenuItem* wItem : *wItems) {
                delete(wItem);
            }
            wItems->clear();
        }
        m_Select = -1;
        Text(m_Placeholder);
        InvalidateSelf();
    }

    tInt tComboBox::IndexOf(tMenuItem* sItem) {
        if ((sItem == nullptr) || !HasMenu()) {
            return(-1);
        }
        std::vector<tMenuItem*> wLeaves;
        Leaves(wLeaves, MenuItems());
        for (tSize wIndex = 0; wIndex < wLeaves.size(); wIndex++) {
            if (wLeaves[wIndex] == sItem) {
                return(tInt(wIndex));
            }
        }
        return(-1);
    }

    tInt tComboBox::IndexOf(tString sLabel) {
        std::vector<tMenuItem*> wLeaves;
        Leaves(wLeaves, MenuItems());
        for (tSize wIndex = 0; wIndex < wLeaves.size(); wIndex++) {
            if (wLeaves[wIndex]->Label() == sLabel) {
                return(tInt(wIndex));
            }
        }
        return(-1);
    }

    // Selection ==============================================================
    void tComboBox::Select(tInt sIndex) {
        if (Item(sIndex) == nullptr) {
            sIndex = -1;
        }
        if (sIndex == m_Select) {
            return;
        }
        m_Select = sIndex;
        Changed();
    }

    tInt tComboBox::Select() { return(m_Select); }

    tMenuItem* tComboBox::SelectedItem() { return(Item(m_Select)); }

    tString tComboBox::SelectedLabel() {
        tMenuItem* wItem = SelectedItem();
        if (wItem == nullptr) {
            return("");
        }
        return(wItem->Label());
    }

    void tComboBox::Changed() {
        tMenuItem* wItem = SelectedItem();
        Text(wItem != nullptr ? wItem->Label() : m_Placeholder);
        InvalidateSelf();
        SelectionChanged.Emit(this, m_Select, wItem);
    }

    void tComboBox::Placeholder(tString sText) {
        m_Placeholder = sText;
        if (m_Select == -1) {
            Text(m_Placeholder);
        }
    }
    tString tComboBox::Placeholder() { return(m_Placeholder); }

    void tComboBox::SvgDropDown(tString sKey) { m_SvgDropDown = sKey; }
    tString tComboBox::SvgDropDown() { return(m_SvgDropDown); }

    void tComboBox::onMenuOpen(tMenu* sMenu) {
        if (m_Select == -1) {
            return;
        }
        // The menu lists the root items. With submenus, the one that holds the selection is
        // highlighted.
        tMenuItem* wSelected = Item(m_Select);
        for (tSize wIndex = 0; wIndex < MenuItems()->Count(); wIndex++) {
            std::vector<tMenuItem*> wLeaves;
            tMenuItem* wRoot = MenuItems()->MenuItem(tInt(wIndex));
            if (wRoot->Count() > 0) {
                Leaves(wLeaves, wRoot);
            } else {
                wLeaves.push_back(wRoot);
            }
            if (std::find(wLeaves.begin(), wLeaves.end(), wSelected) != wLeaves.end()) {
                sMenu->SelectIndex(tInt(wIndex));
                return;
            }
        }
    }

    void tComboBox::Properties(vector<tPropertyDesc>& sList) {
        tButton::Properties(sList);
        AddProperty(sList, "svg-dropdown", "Menu", tPropertyKind::Text);
        AddProperty(sList, "menu-class", "Menu", tPropertyKind::Text);
        AddProperty(sList, "menu-w", "Menu", tPropertyKind::Length);
        AddProperty(sList, "menu-max", "Menu", tPropertyKind::Number);
        AddProperty(sList, "select", "Menu", tPropertyKind::Number);
    }

    tBool tComboBox::PropertyText(const tChar* sName, tString& sValue) {
        if (tButton::PropertyText(sName, sValue)) {
            return true;
        }
        tString wName = (sName != nullptr) ? tString(sName) : tString();
        if (wName == "svg-dropdown") { sValue = SvgDropDown(); return true; }
        if (wName == "select") { sValue = (Select() < 0) ? tString() : std::to_string(Select()); return true; }
        return false;
    }

    tBool tComboBox::SetPropertyText(const tChar* sName, const tString& sValue) {
        tString wName = (sName != nullptr) ? tString(sName) : tString();
        if (wName == "svg-dropdown") { SvgDropDown(sValue); Invalidate(); return true; }
        if (wName == "select") { Select((sValue == "") ? -1 : std::atoi(sValue.c_str())); return true; }
        return tButton::SetPropertyText(sName, sValue);
    }

    // XML ====================================================================
    void tComboBox::ReadXML(tXmlNode* sNode) {
        // tButton reads a <menu> child; the combo lists its <item> directly.
        tButton::ReadXML(sNode);
        Placeholder(sNode->AttributeString("text"));
        // Absent attributes keep what a <menu> child may have set.
        if (sNode->Attribute("menu-class") != nullptr) {
            MenuClass(sNode->AttributeString("menu-class"));
        }
        if (sNode->Attribute("menu-w") != nullptr) {
            MenuWidth(tWidget::UnitFromText(sNode->Attribute("menu-w")));
        }
        if (sNode->Attribute("menu-max") != nullptr) {
            MenuMaxItems(std::atoi(sNode->Attribute("menu-max")));
        }
        MenuItems()->ReadXML(sNode);
        const tChar* wSelect = sNode->Attribute("select");
        if (wSelect != nullptr) {
            Select(std::atoi(wSelect));
        }
    }

    // Paint ==================================================================
    SkScalar tComboBox::MarkerSize() {
        if (m_SvgDropDown == "") {
            return(0);
        }
        SkRect wRect = PaddingRect();
        return(wRect.height() < wRect.width() ? wRect.height() : wRect.width());
    }

    SkRect tComboBox::TextRect() {
        SkRect wRect = PaddingRect();
        wRect.fRight -= MarkerSize();
        if (wRect.fRight < wRect.fLeft) {
            wRect.fRight = wRect.fLeft;
        }
        return(wRect);
    }

    void tComboBox::onPaint(SkCanvas* sCanvas) {
        // Not tButton::onPaint: its SvgKey sits on the left, the marker goes right.
        tLabel::onPaint(sCanvas);
        SkScalar wSide = MarkerSize();
        if (wSide <= 0) {
            return;
        }
        SkRect wRect = PaddingRect();
        wRect.fLeft = wRect.fRight - wSide;
        wRect.fTop = wRect.centerY() - wSide / 2;
        wRect.fBottom = wRect.fTop + wSide;
        tResourceRoot* wResourceRoot = Window()->ResourceRoot();
        EnsureComboSvg(wResourceRoot);
        wResourceRoot->PaintSvg(m_SvgDropDown, sCanvas, wRect);
    }

    // Keyboard ===============================================================
    tBool tComboBox::onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) {
        if (sState == skui::InputState::kDown) {
            switch (sKey) {
            case skui::Key::kDown: {
                if (m_Select + 1 < tInt(Count())) {
                    Select(m_Select + 1);
                }
                return(true);
            }
            case skui::Key::kUp: {
                if (m_Select > 0) {
                    Select(m_Select - 1);
                }
                return(true);
            }
            default: break;
            }
        }
        // Enter opens the popup.
        return(tButton::onKey(sKey, sState, sModifierKey));
    }

} // end of namespace SkUI
