//=============================================================================
// SKWidget Menu
/**
 * @page SkMenu
 * @par
 * @par SkMenu  for List of string
 */
 //! Class ancestor of all classes
//=============================================================================

#include "../include/SkMenu.hpp"
#include "../include/SkWindow.hpp"

#include "include/core/SkData.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace SkUI {

namespace {

    // Fallback submenu marker. A file already stored under this key is left in place.
    void EnsureMenuSvg(tResourceRoot* sRoot) {
        static tBool sLoaded = false;
        if (sLoaded || (sRoot == nullptr)) {
            return;
        }
        sLoaded = true;
        const tChar* wSvg =
            "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"24\" height=\"24\" viewBox=\"0 0 24 24\">"
            "<path d=\"M9 6 L15 12 L9 18\" fill=\"none\" stroke=\"#3C4A59\" stroke-width=\"2.2\" stroke-linecap=\"round\" stroke-linejoin=\"round\"/>"
            "</svg>";
        sRoot->LoadSvgFromData("chevron_right", SkData::MakeWithCopy(wSvg, std::strlen(wSvg)));
    }

    // True when any row carries an icon, so the label column stays aligned.
    tBool MenuShowsIcon(tMenu* sMenu) {
        if (sMenu == nullptr) {
            return false;
        }
        for (tInt wIndex = 0; wIndex < static_cast<tInt>(sMenu->Count()); wIndex++) {
            tMenuItem* wItem = sMenu->MenuItem(wIndex);
            if ((wItem != nullptr) && (wItem->Svg() != "")) {
                return true;
            }
        }
        return false;
    }

    // Square on the left of the row. The side is the row height.
    SkRect MenuIconRect(SkRect sRow) {
        SkScalar wSide = sRow.height();
        if (wSide > sRow.width()) {
            wSide = sRow.width();
        }
        if (wSide < 1) {
            wSide = 1;
        }
        return SkRect::MakeXYWH(sRow.fLeft, sRow.centerY() - wSide * 0.5f, wSide, wSide);
    }

}

    // List Box Item ==========================================================
    tMenuItem::tMenuItem() : tClass(), m_Object(nullptr) , m_Label(""), m_Svg(""){}
    tMenuItem::tMenuItem(tString sLabel, tVirtualClass* sObject) : tClass(), m_Object(sObject), m_Label(sLabel), m_Svg("") {}

    tMenuItem::~tMenuItem() {
        for (auto wMenuItem : m_ItemVector) {
            delete(wMenuItem);
        }
        if (m_Object != nullptr) { delete(m_Object); }
    };

    tString tMenuItem::Label() { return(m_Label); }
    void tMenuItem::Svg(tString sKey) { m_Svg = sKey; }
    tString tMenuItem::Svg() { return(m_Svg); }
    tVirtualClass* tMenuItem::Object() { return(m_Object); }

    tMenuItem* tMenuItem::AddItem(tString sLabel, tVirtualClass* sObject) {
        tMenuItem* wMenuItem = new tMenuItem(sLabel, sObject);
        m_ItemVector.push_back(wMenuItem);
        return(wMenuItem);
    }

    tMenuItem* tMenuItem::MenuItem(tInt sIndex) {
        if ((sIndex >= 0) && (sIndex < m_ItemVector.size())) {
            return(m_ItemVector[sIndex]);
        }
        return(nullptr);
    }

    tSize tMenuItem::Count() { return(m_ItemVector.size()); };

    void tMenuItem::ReadXML(tXmlNode* sNode) {
        for (tXmlNode* wChild = sNode->FirstChild(); wChild != nullptr; wChild = wChild->Next()) {
            if (wChild->Name() != "item") {
                continue;
            }
            tMenuItem* wItem = AddItem(wChild->AttributeString("text"), nullptr);
            wItem->Svg(wChild->AttributeString("svg"));
            wItem->ReadXML(wChild);
        }
    }

    tMenuItem::SkMenuItemVector* tMenuItem::MenuItemVector() { return(&m_ItemVector); }

    // Visitor Menu =======================================================
    tVisitorMenu::tVisitorMenu() : tVisitor() {};

    void tVisitorMenu::SetFormat(tMenu* sSender, tString wSpeudoClass) {
        m_DelegateCss.InitFormat(tWindow::Instance()->FormatRoot(), sSender->StyleClass(), sSender->StyleId() + "." + wSpeudoClass, wSpeudoClass);
        m_DelegateCss.Inherit(sSender->Format());
    }

    SkScalar tVisitorMenu::GetItemSize(tMenu* sSender, tMenuItem* sMenuItem, tTypeSelect sTypeSelect) {
        tString wSelectCss = "root";
        switch (sTypeSelect) {
        case SkUI::tTypeSelect::Normal: wSelectCss = "root"; break;
        case SkUI::tTypeSelect::Select: wSelectCss = "active"; break;
        case SkUI::tTypeSelect::Hover: wSelectCss = "hover"; break;
        default:
            break;
        }
        m_DelegateCss.Inherit(sSender->Format());
        tFormatCss* wFormat = m_DelegateCss.SetFormat(tWindow::Instance()->FormatRoot(), wSelectCss);
        m_DelegateCss.SetMarginBorderAndPadding(sSender->PaddingRect(), sSender->Zoom());
        m_DelegateText.SetFormat(wFormat, sSender->Zoom());
        SkScalar wHeight = onGetItemSize(sSender, sMenuItem, sTypeSelect);
        return(wHeight + m_DelegateCss.MarginBorderPaddingHeight());

    }
    SkScalar tVisitorMenu::GetItemWidth(tMenu* sSender, tMenuItem* sMenuItem) {
        m_DelegateCss.Inherit(sSender->Format());
        tFormatCss* wFormat = m_DelegateCss.SetFormat(tWindow::Instance()->FormatRoot(), "root");
        m_DelegateCss.SetMarginBorderAndPadding(sSender->PaddingRect(), sSender->Zoom());
        m_DelegateText.SetFormat(wFormat, sSender->Zoom());
        SkScalar wAdvance = 0;
        m_DelegateText.GetTextRunAdvances(sMenuItem->Label(), nullptr, wAdvance);
        SkScalar wRow = onGetItemSize(sSender, sMenuItem, tTypeSelect::Normal);
        if (MenuShowsIcon(sSender)) {
            // The icon column is reserved on every row, plus the gap before the label.
            wAdvance += wRow + 4;
        }
        if (sMenuItem->Count() != 0) {
            // Room for the submenu glyph, a square the height of the item.
            wAdvance += wRow;
        }
        return(wAdvance + m_DelegateCss.MarginBorderPaddingWidth());
    }

    void tVisitorMenu::Paint(tMenu* sSender, tMenuItem* sMenuItem, SkCanvas* sCanvas, SkRect sRect, tTypeSelect sTypeSelect) {
        onPrePaint(sSender, sMenuItem, sCanvas, sRect, sTypeSelect);
        onPaint(sSender, sMenuItem, sCanvas, m_DelegateCss.PaddingRect(), sTypeSelect);
    }

    SkScalar tVisitorMenu::onGetItemSize(tMenu* sSender, tMenuItem* sMenuItem, tTypeSelect sTypeSelect) {
        SkScalar wHeight = (m_DelegateText.FontSize() + 2);
        return(wHeight);
    }

    void tVisitorMenu::onPrePaint(tMenu* sSender, tMenuItem* sMenuItem, SkCanvas* sCanvas, SkRect sRect, tTypeSelect sTypeSelect) {
        m_DelegateCss.SetMarginBorderAndPadding(sRect, sSender->Zoom());
        sCanvas->save();
        m_DelegateCss.DrawBorder(sCanvas);
        sCanvas->restore();
    }

    void tVisitorMenu::onPaint(tMenu* sSender, tMenuItem* sMenuItem, SkCanvas* sCanvas, SkRect sRect, tTypeSelect sTypeSelect) {
        tString wText = sMenuItem->Label();
        SkScalar* wCharSize = (SkScalar*)tApplication::Instance()->AllocTemporary(sizeof(SkScalar) * wText.length());
        SkScalar wTotalSize;

        SkRect wTextRect = m_DelegateCss.PaddingRect();
        SkRect wIcon = SkRect::MakeEmpty();
        SkRect wMark = SkRect::MakeEmpty();
        if (MenuShowsIcon(sSender)) {
            wIcon = MenuIconRect(wTextRect);
            wTextRect.fLeft = wIcon.fRight + 4;
            if (wTextRect.fLeft > wTextRect.fRight) {
                wTextRect.fLeft = wTextRect.fRight;
            }
        }
        if ((sMenuItem->Count() != 0) && (sSender->SvgSubMenu() != "")) {
            // Square of the row, on the right, centered. The file size is not a pixel size.
            wMark = MenuIconRect(wTextRect);
            wMark.offset(wTextRect.fRight - wMark.fRight, 0);
            wTextRect.fRight = wMark.fLeft;
            if (wTextRect.fRight < wTextRect.fLeft) {
                wTextRect.fRight = wTextRect.fLeft;
            }
        }
        m_DelegateText.Rect(wTextRect);
        m_DelegateText.GetTextRunAdvances(wText, wCharSize, wTotalSize);
        m_DelegateText.DrawText(sCanvas, wText);
        tResourceRoot* wResourceRoot = sSender->Window()->ResourceRoot();
        if ((wResourceRoot != nullptr) && !wIcon.isEmpty() && (sMenuItem->Svg() != "")) {
            wResourceRoot->PaintSvg(sMenuItem->Svg(), sCanvas, wIcon);
        }
        if ((wResourceRoot != nullptr) && !wMark.isEmpty()) {
            EnsureMenuSvg(wResourceRoot);
            wResourceRoot->PaintSvg(sSender->SvgSubMenu(), sCanvas, wMark);
        }

    }
    void tVisitorMenu::onItemChange(tMenu* sSender, tMenuItem* sMenuItem) {}


    // Menu Widget =========================================================
    tMenu::tMenu() : tWidget(), m_SvgSubMenu(""), m_MenuItemOwner(true), m_Top(0), m_Bottom(0), m_Select(0), m_FirstTime(true) {}

    tMenu::tMenu(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) :
        SkUI::tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable),  m_SvgSubMenu(""), m_MenuItemOwner(true), m_Top(0), m_Bottom(0), m_Select(0), m_FirstTime(true) {}

    tMenu::~tMenu() {
        if (m_MenuItemOwner) {
            for (auto wMenuItem : m_ItemVector) {
                delete(wMenuItem);
            }
        }
    }

    tString tMenu::InternalClass() { return("menu"); }

    void tMenu::ReadSvg(tXmlNode* sNode) {
        tString wKey = sNode->AttributeString("submenu-svg");
        if (wKey != "") {
            SvgSubMenu(wKey);
        }
    }

    void tMenu::Visitor(tVisitorMenu* sVisitor) { tWidget::Visitor(sVisitor); }
    tVisitorMenu* tMenu::Visitor() { return(dynamic_cast<tVisitorMenu*>(m_Visitor)); }

    void tMenu::Select(tInt sIndex) {
        if (sIndex == m_Select) {
            return;
        }
        m_Select = sIndex;
        NotifySelection();
    }

    void tMenu::SelectIndex(tInt sIndex) {
        if (MenuItem(sIndex) == nullptr) {
            return;
        }
        Select(sIndex);
        InvalidateSelf();
    }

    tInt tMenu::SelectIndex() { return(m_Select); }

    void tMenu::NotifySelection() {
        tMenuItem* wItem = MenuItem(m_Select);
        if (wItem == nullptr) {
            return;
        }
        GetVisitor()->onItemChange(this, wItem);
        ItemChanged.Emit(this, wItem);
    }

    void tMenu::Activate() {
        tMenuItem* wItem = MenuItem(m_Select);
        if ((wItem == nullptr) || (wItem->Count() > 0)) {
            return;
        }
        ItemActivated.Emit(this, wItem);
    }

    tBool tMenu::IsPopup() { return(Window()->Modal() == this); }

    void tMenu::CloseMenus() {
        // An inline menu is not on the modal stack: nothing to close.
        if (!IsPopup()) {
            return;
        }
        tWindow* wWindow = Window();
        // This menu first, then the parent menus below it on the stack.
        while (dynamic_cast<tMenu*>(wWindow->Modal()) != nullptr) {
            wWindow->CloseModal();
        }
    }
    
    tVisitorMenu* tMenu::GetVisitor() {
        tVisitorMenu* wVisitor = dynamic_cast<tVisitorMenu*>(m_Visitor);
        if (wVisitor == nullptr) {
            return(&m_VisitorDefault);
        }
        return(wVisitor);
    }

    void tMenu::SvgSubMenu(tString sSvgSubMenu) { m_SvgSubMenu = sSvgSubMenu; }
    tString tMenu::SvgSubMenu() { return(m_SvgSubMenu); }

    void tMenu::AssignMenuItem(tMenuItem::SkMenuItemVector* sMenuItemVector) {
        m_ItemVector.assign(sMenuItemVector->begin(), sMenuItemVector->end());
        m_MenuItemOwner = false;
    }

    void tMenu::MaxItems(tInt sCount) { m_MaxItems = (sCount > 0) ? sCount : 0; }
    tInt tMenu::MaxItems() { return(m_MaxItems); }

    SkScalar tMenu::ItemsHeight(tInt sFrom, tInt sTo) {
        tVisitorMenu* wVisitor = GetVisitor();
        SkScalar wHeight = 0;
        for (tInt wIndex = sFrom; wIndex < sTo; wIndex++) {
            tMenuItem* wMenuItem = MenuItem(wIndex);
            if (wMenuItem == nullptr) {
                break;
            }
            wHeight += wVisitor->GetItemSize(this, wMenuItem, tTypeSelect::Normal);
        }
        return(wHeight);
    }

    tInt tMenu::MaxTop() {
        SkScalar wRoom = m_DelegateCss.PaddingRect().height();
        tInt wCount = tInt(m_ItemVector.size());
        tInt wTop = 0;
        while ((wTop < wCount - 1) && (ItemsHeight(wTop, wCount) > wRoom)) {
            wTop++;
        }
        return(wTop);
    }

    void tMenu::EnsureSelectVisible() {
        if (m_Select < 0) {
            return;
        }
        if (m_Select < m_Top) {
            m_Top = m_Select;
        }
        SkScalar wRoom = m_DelegateCss.PaddingRect().height();
        while ((m_Top < m_Select) && (ItemsHeight(m_Top, m_Select + 1) > wRoom)) {
            m_Top++;
        }
    }

    void tMenu::PaintScrollThumb(SkCanvas* sCanvas) {
        tInt wMaxTop = MaxTop();
        if (wMaxTop <= 0) {
            return;
        }
        SkRect wPad = m_DelegateCss.PaddingRect();
        SkScalar wTotal = ItemsHeight(0, tInt(m_ItemVector.size()));
        if (wTotal <= 0) {
            return;
        }
        SkScalar wThumb = wPad.height() * wPad.height() / wTotal;
        if (wThumb < 16) {
            wThumb = 16;
        }
        SkScalar wTravel = wPad.height() - wThumb;
        SkScalar wTop = wPad.fTop + wTravel * SkScalar(m_Top) / SkScalar(wMaxTop);
        SkScalar wWidth = 4 * Zoom();
        SkPaint wPaint;
        wPaint.setAntiAlias(true);
        wPaint.setColor(SkColorSetARGB(110, 60, 74, 89));
        sCanvas->drawRRect(SkRRect::MakeRectXY(SkRect::MakeXYWH(wPad.fRight - wWidth - 2, wTop, wWidth, wThumb), wWidth / 2, wWidth / 2), wPaint);
    }

    void tMenu::OpenSubMenu(tMenuItem* sMenuItem,SkPoint sPoint) {
        tMenu* wMenu = new tMenu(tString(Id()+".SubMenu"),
            tDisplay::Absolute,
            tUnitCss(sPoint.fX, tUnitMetrics::pixels),
            tUnitCss(sPoint.fY, tUnitMetrics::pixels),
            tUnitCss(Width() / Zoom(), tUnitMetrics::pixels), // Same width as this menu.
            tUnitCss(0, tUnitMetrics::pixels),                // Height comes from the items.
            true);
        wMenu->Movable(false);
        if (SubClass() != "") {
            wMenu->SubClass(SubClass());
        }

        wMenu->SvgSubMenu(SvgSubMenu());
        wMenu->MaxItems(m_MaxItems);
        wMenu->AssignMenuItem(sMenuItem->MenuItemVector());
        // The submenu closes before this menu, so 'this' outlives the connection.
        wMenu->ItemActivated.Connect([this](tMenu*, tMenuItem* sItem) {
            ItemActivated.Emit(this, sItem);
        });

        if (!tWindow::Instance()->OpenModal(wMenu)) {
            delete(wMenu);
        };

    }

    tBool tMenu::ExecuteSelect() {
        SkRect wRect = RectMenuItem(m_Select);
        tMenuItem* wMenuItem = MenuItem(m_Select);
        if (wMenuItem != nullptr) {
            if (wMenuItem->Count() > 0) {
                SkPoint wPoint;
                PointChildToGlobal(wRect.fRight - wRect.width() / 8, wRect.fTop, wPoint);
                wPoint.fX /= Zoom();
                wPoint.fY /= Zoom();
                OpenSubMenu(wMenuItem, wPoint);
                return(true);
            }
        }
        return(false);
    }

    tMenuItem* tMenu::AddItem(tString sLabel, tVirtualClass* sObject) {
        tMenuItem* wMenuItem = new tMenuItem(sLabel, sObject);
        m_ItemVector.push_back(wMenuItem);
        return(wMenuItem);
    }

    tMenuItem* tMenu::MenuItem(tInt sIndex) {
        if ((sIndex >= 0) && (sIndex < m_ItemVector.size())) {
            return(m_ItemVector[sIndex]);
        }
        return(nullptr);
    }

    SkRect tMenu::RectMenuItem(tInt sIndex) {
        // Get Call Back ======================================================
        tVisitorMenu* wVisitor = GetVisitor();
        SkRect wRect=PaddingRect();
        tTypeSelect wTypeSelect;
        SkScalar wSizeItem = 0;
        SkScalar wPos = wRect.fTop;
        if ((sIndex >= 0) && (sIndex < m_ItemVector.size())) {
            // The items above the first visible one take no room.
            for (tInt wIndex  = std::min(m_Top, sIndex); wIndex <= sIndex; wIndex++) {
                if (wIndex == m_Select) {
                    wTypeSelect = tTypeSelect::Select;
                }
                else {
                    wTypeSelect = tTypeSelect::Normal;
                }
                tMenuItem* wMenuItem = m_ItemVector[wIndex];
                wSizeItem = wVisitor->GetItemSize(this, wMenuItem, wTypeSelect);

                wRect.fTop = wPos;
                wPos += wSizeItem;
                wRect.fBottom = wPos;
            }
        }
        return(wRect);
    }

    tSize tMenu::Count() { return(m_ItemVector.size()); };

    tInt tMenu::ReturnPosMouse(SkRect& sRect, SkScalar sX, SkScalar sY) {
        // Get Call Back ======================================================
        tVisitorMenu* wVisitor = GetVisitor();
        SkRect wPaddingRect = m_DelegateCss.PaddingRect();
        tInt wIndex = m_Top;
        sRect = wPaddingRect;
        SkScalar wPos = sRect.fTop;
        SkScalar wSizeItem = 0;
        tMenuItem* wMenuItem = MenuItem(wIndex++);
        tTypeSelect wTypeSelect = tTypeSelect::Normal;
#ifdef _DEBUG
        cout << "ReturnPosMouse  X=" << sX << " Y=" << sY;
        cout << "=================================================" << endl;
#endif // _DEBUG
        // Loop on items
        while (wMenuItem != nullptr) {
            if (wIndex - 1 == m_Select) {
                wTypeSelect = tTypeSelect::Select;
            }
            else {
                wTypeSelect = tTypeSelect::Normal;
            }
            wSizeItem = wVisitor->GetItemSize(this, wMenuItem, wTypeSelect);

            sRect.fTop = wPos;
            wPos += wSizeItem;
            sRect.fBottom = wPos;
#ifdef _DEBUG
            cout << "Position " << (wIndex - 1) << " X=" << sX << " Y=" << sY;
            cout << " SizeItem= " << wSizeItem << " Rect " << sRect.fTop << ":" << sRect.fBottom << endl;
#endif // _DEBUG
            if (((sY > sRect.fTop) && (sY < sRect.fBottom)) &&
                ((sX > sRect.fLeft) && (sX < sRect.fRight))) {
                return(wIndex - 1);
            }

            if (wPos > wPaddingRect.fBottom) {
                m_Bottom = wIndex - 1;
                return(-1);
            }

            wMenuItem = MenuItem(wIndex++);
        }
        return(-1);
    };

    SkScalar tMenu::MenuHeight() {
        // Get Call Back ======================================================
        tVisitorMenu* wVisitor = GetVisitor();
        SkScalar  wHeight = 0;
        tInt wIndex = 0;
        tMenuItem* wMenuItem = MenuItem(wIndex++);
        // Loop on items
        while (wMenuItem != nullptr) {
            tTypeSelect wTypeSelect = tTypeSelect::Normal;
            if (wIndex - 1 == m_Select) {
                wTypeSelect = tTypeSelect::Select;
            }
            if (wVisitor != nullptr) {
                wHeight+= wVisitor->GetItemSize(this, wMenuItem, wTypeSelect);
            } else {
                wHeight+= m_VisitorDefault.GetItemSize(this, wMenuItem, wTypeSelect);
            }
            wMenuItem = MenuItem(wIndex++);
        }
        return(wHeight);
    }

    void tMenu::onInit() {
        // An inline menu is sized and placed by its parent layout (see IntrinsicText).
        if (!IsPopup()) {
            return;
        }
        m_DelegateCss.SetMarginBorderAndPadding(this);
        m_WheelCarry = 0;
        // A long list shows m_MaxItems of them and scrolls.
        SkScalar wItems = MenuHeight();
        if ((m_MaxItems > 0) && (tInt(m_ItemVector.size()) > m_MaxItems)) {
            wItems = ItemsHeight(0, m_MaxItems);
        }
        Height(wItems + m_DelegateCss.MarginBorderPaddingHeight());
        // Height() writes the size without refreshing the CSS box. The popup
        // would otherwise keep the zero-height rect from its constructor.
        m_DelegateCss.Rect(SkRect::MakeWH(Width(), Height()));
        m_DelegateCss.SetMarginBorderAndPadding(this);
        onResize(Width(), Height());
        // A popup that would overflow the window is pulled up to its bottom edge.
        SkRect wPaddingRoot = Window()->Root()->PaddingRect();
        if ((m_Position.fY + m_Size.fY) > wPaddingRoot.height()) {
            m_Position.fY = wPaddingRoot.height() - Height();
        }
        // The highlighted item (the selection of a combo box) is in view when it opens.
        EnsureSelectVisible();
    }

    void tMenu::ReadXML(tXmlNode* sNode) {
        tWidget::ReadXML(sNode);
        for (tXmlNode* wChild = sNode->FirstChild(); wChild != nullptr; wChild = wChild->Next()) {
            if (wChild->Name() != "item") {
                continue;
            }
            tMenuItem* wItem = AddItem(wChild->AttributeString("text"), nullptr);
            wItem->Svg(wChild->AttributeString("svg"));
            wItem->ReadXML(wChild);
        }
    }

    tBool tMenu::XmlChildrenConsumed() { return true; }

    void tMenu::IntrinsicText(SkScalar& sWidth, SkScalar& sHeight) {
        // The item format may not be bound yet when the parent measures its children.
        tVisitorMenu* wVisitor = GetVisitor();
        wVisitor->SetFormat(this, "item");
        sWidth = 0;
        for (tInt wIndex = 0; wIndex < tInt(Count()); wIndex++) {
            SkScalar wWidth = wVisitor->GetItemWidth(this, MenuItem(wIndex));
            if (wWidth > sWidth) sWidth = wWidth;
        }
        sHeight = MenuHeight();
    }

    void tMenu::ApplyFormat() {
        tWidget::ApplyFormat();
        //SkFormatCss* wFormat = m_DelegateCss.Format();

        tVisitorMenu* wVisitor = GetVisitor();
        wVisitor->SetFormat(this, "item");

        if (m_FirstTime) {
            m_FirstTime = false;
            onInit();
        }
    };

    tBool tMenu::onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        tWidget::onMouseDown(sX, sY, sModifierKey);
        SkRect wRect = PaddingRect();
        if ((sX >= wRect.fLeft) && ((sY >= wRect.fTop)) && ((sX <= wRect.fRight) && (sY <= wRect.fBottom))) {
            tInt wSelect = ReturnPosMouse(wRect, sX, sY);
            if (wSelect != -1) {
                Select(wSelect);
                if (ExecuteSelect()) return(true);
                // A leaf waits for the release. A file dialog only opens from
                // the click, and the press is not a click for the browser.
                return(true);
            }
        }
        /* Click outside the items: a popup closes and hands the press to the parent menu */
        if (!IsPopup()) {
            return(true);
        }
        SkPoint wPointOrigin;
        PointChildToGlobal(sX, sY, wPointOrigin);
        Window()->CloseModal();
        // Is SubMenu Modal redirect mouse Down
        tWidget* wModal = Window()->Modal();
        if (wModal != nullptr) {
            tMenu* wMenu = dynamic_cast<tMenu*>(wModal);
            if (wMenu != nullptr) {
                SkPoint wPointDestination;
                wMenu->PointGlobalToChild(wPointOrigin.fX, wPointOrigin.fY, wPointDestination);
                wMenu->onMouseDown(wPointDestination.fX, wPointDestination.fY, sModifierKey);
            }
        }
        return(false);
    }

    tBool tMenu::onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        tWidget::onMouseMove(sX, sY, sModifierKey);
        SkRect wRect;
        tInt wSelect = ReturnPosMouse(wRect, sX, sY);
        if (wSelect != -1) {
            Select(wSelect);
            InvalidateSelf();
        }
        return(true);
    };
    
    tBool tMenu::onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        SkRect wRect = PaddingRect();
        if ((sX >= wRect.fLeft) && (sY >= wRect.fTop) && (sX <= wRect.fRight) && (sY <= wRect.fBottom)) {
            tInt wSelect = ReturnPosMouse(wRect, sX, sY);
            tMenuItem* wItem = (wSelect == -1) ? nullptr : MenuItem(wSelect);
            // A submenu already opened on the press. A leaf runs on the release.
            if ((wItem != nullptr) && (wItem->Count() == 0)) {
                Select(wSelect);
                Activate();
                CloseMenus();
                return(false);
            }
        }
        return(true);
    }

    
    tBool tMenu::onMouseScroll(SkScalar sDeltaX, SkScalar sDeltaY, tBool sPixels, tScrollPhase sPhase, skui::ModifierKey sModifierKey) {
        (void)sDeltaX;
        (void)sPhase;
        (void)sModifierKey;
        // Notches are counted in onMouseWheel. A zero delta is only a gesture phase.
        if (!sPixels || (sDeltaY == 0)) {
            return(false);
        }
        tInt wMaxTop = MaxTop();
        if (wMaxTop <= 0) {
            return(false);
        }
        // The window used to fold every pixel gesture into one row. The distance is kept:
        // one row per row of travel, and a shorter tick still moves one row.
        SkScalar wRow = ItemsHeight(0, 1);
        if (wRow < 1) {
            wRow = 1;
        }
        m_WheelCarry += sDeltaY;
        tInt wRows = tInt(m_WheelCarry / wRow);
        if (wRows == 0) {
            wRows = (m_WheelCarry > 0) ? 1 : -1;
            m_WheelCarry = 0;
        } else {
            m_WheelCarry -= SkScalar(wRows) * wRow;
        }
        tInt wTop = m_Top + wRows;
        if (wTop < 0) wTop = 0;
        if (wTop > wMaxTop) wTop = wMaxTop;
        if (wTop == m_Top) {
            return(true);
        }
        m_Top = wTop;
        InvalidateSelf();
        return(true);
    }

    tBool tMenu::onMouseWheel(SkScalar sDelta, skui::ModifierKey sModifierKey) {
        // A list that does not fit scrolls by items. The highlight follows the pointer.
        tInt wMaxTop = MaxTop();
        if (wMaxTop > 0) {
            // One notch is three rows. A long parent list stays usable.
            tInt wSteps = tInt(std::fabs(sDelta));
            if (wSteps < 1) wSteps = 1;
            wSteps *= 3;
            if (sDelta < 0) wSteps = -wSteps;
            tInt wTop = m_Top + wSteps;
            if (wTop < 0) wTop = 0;
            if (wTop > wMaxTop) wTop = wMaxTop;
            m_Top = wTop;
            InvalidateSelf();
            return(true);
        }
        if (sDelta > 0) {
            onKey(skui::Key::kDown, skui::InputState::kDown, sModifierKey);
        }
        else {
            onKey(skui::Key::kUp, skui::InputState::kDown, sModifierKey);
        }
        return(true);
    }


    tBool tMenu::onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) {
        tBool wOk = false;

        if (sState == skui::InputState::kDown) {
            switch (sKey) {
            case skui::Key::kRight:
            case skui::Key::kOK : {
                if (m_Select != -1) {
                    if (ExecuteSelect()) return(true);
                    Activate();
                    CloseMenus();
                }
                wOk = true;
                break;
            }
            case  skui::Key::kEscape: {
                if (IsPopup()) {
                    Window()->CloseModal();
                }
                wOk = true;
                break;
            }
            case  skui::Key::kDown: {
                if (m_Select < m_ItemVector.size()-1) {
                    Select(m_Select + 1);
                    EnsureSelectVisible();
                    InvalidateSelf();
                }
                wOk = true;
                break;
            }
            case  skui::Key::kUp: {
                if (m_Select > 0) {
                    Select(m_Select - 1);
                    if (m_Top > m_Select) m_Top = m_Select;
                    InvalidateSelf();
                }
                wOk = true;
                break;
            }
            case skui::Key::kLeft: {
                wOk = true;
                break;
            }
            default: break;
            }
        }
        return(wOk);
    }

    void tMenu::onPrePaint(SkCanvas* sCanvas) {
    }

    void tMenu::onPaint(SkCanvas* sCanvas) {
        tWidget::onPaint(sCanvas);
        // Get Call Back ======================================================
        tVisitorMenu* wVisitor = GetVisitor();
        sCanvas->clipRRect(*m_DelegateCss.Inner());

        SkRect wPaddingRect = m_DelegateCss.PaddingRect();
        tInt wIndex = m_Top;
        SkRect wMenuPaddingRect = wPaddingRect;
        SkScalar wPos = wMenuPaddingRect.fTop;
        SkScalar wSizeItem = 0;
        tMenuItem* wMenuItem = MenuItem(wIndex++);
        // Loop on items
        while (wMenuItem != nullptr) {
            tTypeSelect wTypeSelect = tTypeSelect::Normal;
            if (wIndex - 1 == m_Select) {
                wTypeSelect = tTypeSelect::Select;
            }

            wSizeItem = wVisitor->GetItemSize(this, wMenuItem, wTypeSelect);

            wMenuPaddingRect.fTop = wPos;
            wPos += wSizeItem;
            wMenuPaddingRect.fBottom = wPos;

            if (wVisitor != nullptr) {
                wVisitor->Paint(this, wMenuItem, sCanvas, wMenuPaddingRect, wTypeSelect);
            }
            else {
                m_VisitorDefault.Paint(this, wMenuItem, sCanvas, wMenuPaddingRect, wTypeSelect);
            }
            // Set Bottom (Last totaly visible)
            if (wPos + wSizeItem > wPaddingRect.fBottom) {
                m_Bottom = max(wIndex - 2, 0);
            }
            // Stop Paint
            if (wPos > wPaddingRect.fBottom) {
                PaintScrollThumb(sCanvas);
                return;
            }


            wMenuItem = MenuItem(wIndex++);
        }
        PaintScrollThumb(sCanvas);
    }

}; // end of namsspace SkUI
