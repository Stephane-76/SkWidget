//=============================================================================
// SKWidget TreeView
/**
 * @page SkTreeView
 * @par
 * @par SkTreeView for a hierarchy of items. See SkTreeView.hpp.
 */
//=============================================================================

#include "../include/SkTreeView.hpp"
#include "../include/SkWindow.hpp"

#include "include/core/SkPathBuilder.h"

#include <algorithm>
#include <cstdlib>


namespace SkUI {

    namespace {

        // Width of one level, in pixels before zoom. Below the minimum the triangle has no room.
        const SkScalar k_DefaultIndent = 16;
        const SkScalar k_MinIndent = 8;
        // Gap between the image of an item and its label, in pixels before zoom.
        const SkScalar k_IconGap = 4;
        // Half the side of the triangle, as a part of the smaller side of its slot.
        const SkScalar k_ToggleSize = 0.28f;
        const std::chrono::milliseconds k_DoubleClickDelay(400);

    }

    // Tree View Item =========================================================
    tTreeViewItem::tTreeViewItem(tTreeView* sTree, tTreeViewItem* sParent, tString sLabel, tVirtualClass* sObject) :
        tClass(),
        m_Label(sLabel),
        m_Svg(""),
        m_Object(sObject),
        m_Tree(sTree),
        m_Parent(sParent),
        m_Children(),
        m_Expanded(true) {}

    tTreeViewItem::~tTreeViewItem() {
        for (auto wChild : m_Children) {
            delete(wChild);
        }
        if (m_Object != nullptr) { delete(m_Object); }
    }

    tString tTreeViewItem::Label() { return(m_Label); }

    void tTreeViewItem::Label(tString sLabel) {
        m_Label = sLabel;
        if (m_Tree->Window() != nullptr) {
            m_Tree->InvalidateSelf();
        }
    }

    void tTreeViewItem::Svg(tString sKey) {
        m_Svg = sKey;
        if (m_Tree->Window() != nullptr) {
            m_Tree->InvalidateSelf();
        }
    }

    tString tTreeViewItem::Svg() { return(m_Svg); }
    tVirtualClass* tTreeViewItem::Object() { return(m_Object); }

    tTreeViewItem* tTreeViewItem::Parent() { return(m_Parent); }
    tInt tTreeViewItem::ChildCount() { return(tInt(m_Children.size())); }

    tTreeViewItem* tTreeViewItem::ChildAt(tInt sIndex) {
        if ((sIndex >= 0) && (sIndex < tInt(m_Children.size()))) {
            return(m_Children[sIndex]);
        }
        return(nullptr);
    }

    tInt tTreeViewItem::Depth() {
        tInt wDepth = 0;
        for (tTreeViewItem* wParent = m_Parent; wParent != nullptr; wParent = wParent->m_Parent) {
            wDepth++;
        }
        return(wDepth);
    }

    tBool tTreeViewItem::Expanded() { return(m_Expanded); }

    tBool tTreeViewItem::IsUnder(tTreeViewItem* sAncestor) {
        for (tTreeViewItem* wParent = m_Parent; wParent != nullptr; wParent = wParent->m_Parent) {
            if (wParent == sAncestor) {
                return(true);
            }
        }
        return(false);
    }

    // TreeView Widget ========================================================
    tTreeView::tTreeView() :
        tWidget(),
        m_RowsDirty(false),
        m_Top(0),
        m_Select(nullptr),
        m_Multi(false),
        m_Indent(k_DefaultIndent),
        m_VertScrollBar(nullptr),
        m_LastClickItem(nullptr) {
        Init();
    }

    tTreeView::tTreeView(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) :
        SkUI::tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable),
        m_RowsDirty(false),
        m_Top(0),
        m_Select(nullptr),
        m_Multi(false),
        m_Indent(k_DefaultIndent),
        m_VertScrollBar(nullptr),
        m_LastClickItem(nullptr) {
        Init();
    }

    tTreeView::~tTreeView() {
        for (auto wItem : m_Roots) {
            delete(wItem);
        }
    }

    tString tTreeView::InternalClass() { return("treeview"); }

    void tTreeView::Init() {
        // Hidden until the rows are taller than the box.
        m_VertScrollBar = new tScrollBar(m_Id + "_V",
            tDisplay::Right,
            tUnitCss(0, tUnitMetrics::pixels),
            tUnitCss(0, tUnitMetrics::pixels),
            tUnitCss(20, tUnitMetrics::pixels),
            tUnitCss(0, tUnitMetrics::pixels),
            false);
        AddChildren(m_VertScrollBar);
        m_VertScrollBar->Receptor(this);
        m_VertScrollBar->IsArrow(false);
        m_VertScrollBar->Visible(false);
    }

    // Items ==================================================================
    tTreeViewItem* tTreeView::AddItem(tString sLabel, tVirtualClass* sObject, tTreeViewItem* sParent) {
        if ((sParent != nullptr) && (sParent->m_Tree != this)) {
            return(nullptr);
        }
        tTreeViewItem* wItem = new tTreeViewItem(this, sParent, sLabel, sObject);
        if (sParent != nullptr) {
            sParent->m_Children.push_back(wItem);
        } else {
            m_Roots.push_back(wItem);
        }
        RowsChanged();
        return(wItem);
    }

    void tTreeView::RemoveItem(tTreeViewItem* sItem) {
        if ((sItem == nullptr) || (sItem->m_Tree != this)) {
            return;
        }
        Forget(sItem);
        tVectorTreeViewItem& wSiblings = (sItem->m_Parent != nullptr) ? sItem->m_Parent->m_Children : m_Roots;
        const auto wFound = std::find(wSiblings.begin(), wSiblings.end(), sItem);
        if (wFound != wSiblings.end()) {
            wSiblings.erase(wFound);
        }
        delete(sItem);
        // The rows may point to what was deleted: none is kept until they are rebuilt.
        m_Rows.clear();
        m_LastClickItem = nullptr;
        RowsChanged();
    }

    void tTreeView::ClearItems() {
        for (auto wItem : m_Roots) {
            delete(wItem);
        }
        m_Roots.clear();
        m_Rows.clear();
        m_RowsDirty = false;
        m_Top = 0;
        m_Select = nullptr;
        m_Extra.clear();
        m_LastClickItem = nullptr;
        m_VertScrollBar->Visible(false);
        if (Window() != nullptr) {
            InvalidateSelf();
        }
    }

    tInt tTreeView::RootCount() { return(tInt(m_Roots.size())); }

    tTreeViewItem* tTreeView::RootAt(tInt sIndex) {
        if ((sIndex >= 0) && (sIndex < tInt(m_Roots.size()))) {
            return(m_Roots[sIndex]);
        }
        return(nullptr);
    }

    void tTreeView::ReadItems(tXmlNode* sNode, tTreeViewItem* sParent) {
        for (tXmlNode* wNode = sNode->FirstChild(); wNode != nullptr; wNode = wNode->Next()) {
            if (wNode->Name() != "item") {
                continue;
            }
            tTreeViewItem* wItem = AddItem(wNode->AttributeString("text"), nullptr, sParent);
            wItem->m_Svg = wNode->AttributeString("svg");
            wItem->m_Expanded = wNode->AttributeBool("expanded", true);
            ReadItems(wNode, wItem);
        }
    }

    void tTreeView::ReadXML(tXmlNode* sNode) {
        tWidget::ReadXML(sNode);
        // The bar was created before the id was known.
        m_VertScrollBar->Id(Id() + "_V");
        if (sNode->Attribute("indent") != nullptr) {
            Indent(SkScalar(atof(sNode->Attribute("indent"))));
        }
        ReadItems(sNode, nullptr);
    }

    tBool tTreeView::XmlChildrenConsumed() { return true; }

    // Rows ===================================================================
    void tTreeView::RowsChanged() {
        m_RowsDirty = true;
        if (Window() != nullptr) {
            InvalidateSelf();
        }
    }

    void tTreeView::CollectRows(tVectorTreeViewItem& sItems) {
        for (auto wItem : sItems) {
            m_Rows.push_back(wItem);
            if (wItem->m_Expanded) {
                CollectRows(wItem->m_Children);
            }
        }
    }

    tBool tTreeView::BuildRows() {
        if (!m_RowsDirty) {
            return(false);
        }
        m_RowsDirty = false;
        m_Rows.clear();
        CollectRows(m_Roots);
        return(true);
    }

    void tTreeView::SyncRows() {
        if (BuildRows()) {
            SetScrollBar();
        }
    }

    tInt tTreeView::RowOf(tTreeViewItem* sItem) {
        if (sItem == nullptr) {
            return(-1);
        }
        const auto wFound = std::find(m_Rows.begin(), m_Rows.end(), sItem);
        if (wFound == m_Rows.end()) {
            return(-1);
        }
        return(tInt(wFound - m_Rows.begin()));
    }

    tTreeViewItem* tTreeView::ShownItem(tTreeViewItem* sItem) {
        if (sItem == nullptr) {
            return(nullptr);
        }
        // The topmost collapsed parent hides everything under it, and has a row itself.
        tTreeViewItem* wShown = sItem;
        for (tTreeViewItem* wParent = sItem->m_Parent; wParent != nullptr; wParent = wParent->m_Parent) {
            if (!wParent->m_Expanded) {
                wShown = wParent;
            }
        }
        return(wShown);
    }

    // Expand and collapse ====================================================
    void tTreeView::SetExpanded(tTreeViewItem* sItem, tBool sExpanded) {
        if ((sItem == nullptr) || (sItem->m_Tree != this) || (sItem->m_Expanded == sExpanded)) {
            return;
        }
        sItem->m_Expanded = sExpanded;
        RowsChanged();
    }

    void tTreeView::SetExpandedAll(tVectorTreeViewItem& sItems, tBool sExpanded) {
        for (auto wItem : sItems) {
            wItem->m_Expanded = sExpanded;
            SetExpandedAll(wItem->m_Children, sExpanded);
        }
    }

    void tTreeView::Expand(tTreeViewItem* sItem) { SetExpanded(sItem, true); }
    void tTreeView::Collapse(tTreeViewItem* sItem) { SetExpanded(sItem, false); }

    void tTreeView::ExpandAll() {
        SetExpandedAll(m_Roots, true);
        RowsChanged();
    }

    void tTreeView::CollapseAll() {
        SetExpandedAll(m_Roots, false);
        RowsChanged();
    }

    void tTreeView::Toggle(tTreeViewItem* sItem) {
        sItem->m_Expanded = !sItem->m_Expanded;
        RowsChanged();
        ItemToggled.Emit(this, sItem);
    }

    // Selection ==============================================================
    tBool tTreeView::Highlighted(tTreeViewItem* sItem) {
        return((sItem == m_Select) || (std::find(m_Extra.begin(), m_Extra.end(), sItem) != m_Extra.end()));
    }

    void tTreeView::Select(tTreeViewItem* sItem) {
        if ((sItem == m_Select) && m_Extra.empty()) {
            return;
        }
        m_Extra.clear();
        m_Select = sItem;
        InvalidateSelf();
        NotifySelection();
    }

    void tTreeView::SelectRow(tInt sRow) {
        if ((sRow < 0) || (sRow >= tInt(m_Rows.size()))) {
            return;
        }
        Select(m_Rows[sRow]);
        // A slot may have changed the tree: the row is looked up again.
        SyncRows();
        ScrollToRow(RowOf(m_Select));
    }

    tTreeViewItem* tTreeView::ItemAt(SkScalar sX, SkScalar sY, SkRect* sRow) {
        SyncRows();
        SkRect wRect;
        const tInt wRow = RowAt(wRect, sX, sY);
        if (wRow < 0) {
            return nullptr;
        }
        if (sRow != nullptr) {
            *sRow = wRect;
        }
        return m_Rows[wRow];
    }

    void tTreeView::SelectItem(tTreeViewItem* sItem) {
        if ((sItem == nullptr) || (sItem->m_Tree != this)) {
            return;
        }
        Select(sItem);
    }

    tTreeViewItem* tTreeView::SelectItem() { return(m_Select); }

    tInt tTreeView::SelectionCount() {
        if (m_Select == nullptr) {
            return tInt(m_Extra.size());
        }
        return tInt(m_Extra.size()) + 1;
    }

    tTreeViewItem* tTreeView::SelectionAt(tInt sAt) {
        if (m_Select != nullptr) {
            if (sAt == 0) {
                return m_Select;
            }
            --sAt;
        }
        if ((sAt < 0) || (sAt >= tInt(m_Extra.size()))) {
            return nullptr;
        }
        return m_Extra[sAt];
    }

    void tTreeView::SetHighlighted(const tVectorTreeViewItem& sItems, tTreeViewItem* sPrimary) {
        m_Extra.clear();
        for (tTreeViewItem* wItem : sItems) {
            if ((wItem != nullptr) && (wItem != sPrimary) && (wItem->m_Tree == this)
                    && (std::find(m_Extra.begin(), m_Extra.end(), wItem) == m_Extra.end())) {
                m_Extra.push_back(wItem);
            }
        }
        if ((sPrimary != nullptr) && (sPrimary->m_Tree == this)) {
            m_Select = sPrimary;
        } else if (m_Extra.empty()) {
            m_Select = nullptr;
        } else {
            m_Select = m_Extra.back();
            m_Extra.pop_back();
        }
        if (Window() != nullptr) {
            InvalidateSelf();
        }
    }

    void tTreeView::ToggleItem(tTreeViewItem* sItem) {
        if (sItem == m_Select) {
            if (m_Extra.empty()) {
                m_Select = nullptr;
            } else {
                m_Select = m_Extra.back();
                m_Extra.pop_back();
            }
        } else {
            const auto wFound = std::find(m_Extra.begin(), m_Extra.end(), sItem);
            if (wFound != m_Extra.end()) {
                m_Extra.erase(wFound);
            } else if (m_Select == nullptr) {
                m_Select = sItem;
            } else {
                m_Extra.push_back(m_Select);
                m_Select = sItem;
            }
        }
        InvalidateSelf();
        NotifySelection();
    }

    void tTreeView::SelectRange(tTreeViewItem* sItem) {
        const tInt wTo = RowOf(sItem);
        if (wTo < 0) {
            return;
        }
        // A primary hidden under a collapsed parent counts from the row that stands for it.
        tInt wAnchor = RowOf(ShownItem(m_Select));
        if (wAnchor < 0) {
            wAnchor = wTo;
        }
        const tInt wFirst = std::min(wAnchor, wTo);
        const tInt wLast = std::max(wAnchor, wTo);
        m_Extra.clear();
        for (tInt wRow = wFirst; wRow <= wLast; ++wRow) {
            if (wRow != wTo) {
                m_Extra.push_back(m_Rows[wRow]);
            }
        }
        m_Select = sItem;
        InvalidateSelf();
        NotifySelection();
    }

    void tTreeView::NotifySelection() {
        // A multi tree can drop its last item: the owner still hears it, with a null item.
        if ((m_Select == nullptr) && !m_Multi) {
            return;
        }
        ItemChanged.Emit(this, m_Select);
    }

    void tTreeView::Activate() {
        if (m_Select == nullptr) {
            return;
        }
        ItemActivated.Emit(this, m_Select);
    }

    void tTreeView::Forget(tTreeViewItem* sItem) {
        const auto wGone = [sItem](tTreeViewItem* sOther) {
            return (sOther == sItem) || sOther->IsUnder(sItem);
        };
        m_Extra.erase(std::remove_if(m_Extra.begin(), m_Extra.end(), wGone), m_Extra.end());
        if ((m_Select != nullptr) && wGone(m_Select)) {
            if (m_Extra.empty()) {
                m_Select = nullptr;
            } else {
                m_Select = m_Extra.back();
                m_Extra.pop_back();
            }
        }
    }

    void tTreeView::RevealSelect() {
        if (m_Select == nullptr) {
            return;
        }
        for (tTreeViewItem* wParent = m_Select->m_Parent; wParent != nullptr; wParent = wParent->m_Parent) {
            if (!wParent->m_Expanded) {
                wParent->m_Expanded = true;
                m_RowsDirty = true;
            }
        }
        // Row heights come from the window's styles: a tree not shown yet has nothing to scroll.
        if (Window() == nullptr) {
            return;
        }
        SyncRows();
        ScrollToRow(RowOf(m_Select));
        InvalidateSelf();
    }

    void tTreeView::Indent(SkScalar sIndent) {
        m_Indent = std::max(k_MinIndent, sIndent);
        if (Window() != nullptr) {
            InvalidateSelf();
        }
    }

    SkScalar tTreeView::Indent() { return(m_Indent); }

    // Row format and geometry ================================================
    tFormatCss* tTreeView::RowFormat(tTypeSelect sTypeSelect) {
        tFormatRoot* wFormatRoot = Window()->FormatRoot();
        m_ItemCss.Inherit(Format());
        // Without an :active rule a highlighted row keeps the base rule.
        if ((sTypeSelect != tTypeSelect::Select) || (m_ItemCss.SetFormat(wFormatRoot, "active") == nullptr)) {
            m_ItemCss.SetFormat(wFormatRoot, "root");
        }
        return(m_ItemCss.Format());
    }

    SkScalar tTreeView::RowHeight(tTreeViewItem* sItem) {
        tFormatCss* wFormat = RowFormat(Highlighted(sItem) ? tTypeSelect::Select : tTypeSelect::Normal);
        m_ItemCss.SetMarginBorderAndPadding(ClientPadding(), Zoom());
        m_ItemText.SetFormat(wFormat, Zoom());
        // FontSize() is already in layout pixels. Measure the line so the row tracks the font.
        SkScalar wHeight = m_ItemText.FontSize();
        if (!sItem->m_Label.empty()) {
            SkScalar wAdvance = 0;
            m_ItemText.GetTextRunAdvances(sItem->m_Label, nullptr, wAdvance);
            if (m_ItemText.TextHeight() > wHeight) {
                wHeight = m_ItemText.TextHeight();
            }
        }
        return(wHeight + m_ItemCss.MarginBorderPaddingHeight());
    }

    SkRect tTreeView::RowContent(tTreeViewItem* sItem, SkRect sRow) {
        RowFormat(Highlighted(sItem) ? tTypeSelect::Select : tTypeSelect::Normal);
        m_ItemCss.SetMarginBorderAndPadding(sRow, Zoom());
        return(m_ItemCss.PaddingRect());
    }

    SkRect tTreeView::ToggleSlot(tTreeViewItem* sItem, SkRect sContent) {
        const SkScalar wIndent = m_Indent * Zoom();
        SkRect wSlot = sContent;
        wSlot.fLeft = sContent.fLeft + wIndent * sItem->Depth();
        wSlot.fRight = wSlot.fLeft + wIndent;
        return(wSlot);
    }

    tInt tTreeView::RowAt(SkRect& sRect, SkScalar sX, SkScalar sY) {
        const SkRect wClient = ClientPadding();
        if ((sX <= wClient.fLeft) || (sX >= wClient.fRight)) {
            return(-1);
        }
        SkScalar wPos = wClient.fTop;
        for (tInt wRow = m_Top; wRow < tInt(m_Rows.size()); ++wRow) {
            const SkScalar wHeight = RowHeight(m_Rows[wRow]);
            // Same rule as the paint: a row cut by the bottom edge is not shown, except the first.
            if ((wRow != m_Top) && (wPos + wHeight > wClient.fBottom)) {
                break;
            }
            if ((sY >= wPos) && (sY < wPos + wHeight)) {
                sRect = SkRect::MakeLTRB(wClient.fLeft, wPos, wClient.fRight, wPos + wHeight);
                return(wRow);
            }
            wPos += wHeight;
        }
        return(-1);
    }

    tInt tTreeView::TopForBottom(tInt sRow) {
        SkScalar wRoom = ClientPadding().height();
        tInt wTop = sRow;
        for (tInt wRow = sRow; wRow >= 0; --wRow) {
            wRoom -= RowHeight(m_Rows[wRow]);
            if (wRoom < 0) {
                break;
            }
            wTop = wRow;
        }
        return(wTop);
    }

    void tTreeView::ScrollToRow(tInt sRow) {
        if (sRow < 0) {
            return;
        }
        if (sRow < m_Top) {
            m_Top = sRow;
        }
        const tInt wTop = TopForBottom(sRow);
        if (wTop > m_Top) {
            m_Top = wTop;
        }
        m_VertScrollBar->Position(m_Top);
    }

    // Scroll bar =============================================================
    SkRect tTreeView::ClientPadding() {
        // A row fills the box inside the tree border. Tree padding stays on the text, not around the row.
        SkRect wBorder = m_DelegateCss.BorderRect();
        SkRect wInner = m_DelegateCss.MarginRect();
        wInner.fLeft += wBorder.fLeft;
        wInner.fTop += wBorder.fTop;
        wInner.fRight -= wBorder.fRight;
        wInner.fBottom -= wBorder.fBottom;
        if (wInner.fRight < wInner.fLeft) wInner.fRight = wInner.fLeft;
        if (wInner.fBottom < wInner.fTop) wInner.fBottom = wInner.fTop;
        if (m_VertScrollBar->Visible() && m_VertScrollBar->Width() > 0) {
            SkScalar wBarLeft = m_VertScrollBar->tWidget::Position().fX;
            if (wBarLeft > wInner.fLeft && wBarLeft < wInner.fRight) wInner.fRight = wBarLeft;
        }
        return(wInner);
    }

    void tTreeView::PlaceScrollBar() {
        if (!m_VertScrollBar->Visible()) {
            return;
        }
        SkRect wBorder = m_DelegateCss.BorderRect();
        SkRect wInner = m_DelegateCss.MarginRect();
        wInner.fLeft += wBorder.fLeft;
        wInner.fTop += wBorder.fTop;
        wInner.fRight -= wBorder.fRight;
        wInner.fBottom -= wBorder.fBottom;
        SkScalar wInset = 2 * Zoom();
        if (wInner.width() <= wInset * 2 || wInner.height() <= wInset * 2) return;
        SkScalar wWidth = 10 * Zoom();
        SkScalar wX = wInner.fRight - wInset - wWidth;
        SkScalar wY = wInner.fTop + wInset;
        SkScalar wHeight = wInner.height() - wInset * 2;
        if (wX < wInner.fLeft) wX = wInner.fLeft;
        if (wHeight < 0) wHeight = 0;
        SkPoint wPos{ wX, wY };
        m_VertScrollBar->IsArrow(false);
        m_VertScrollBar->tWidget::Position(wPos);
        m_VertScrollBar->onResize(wWidth, wHeight);
    }

    void tTreeView::SetScrollBar() {
        // An empty box has no height yet: the bar waits for the layout.
        if (ClientPadding().height() <= 0) {
            return;
        }
        const tInt wCount = tInt(m_Rows.size());
        // First row that still shows the last one. 0 means every row fits.
        const tInt wMaxTop = (wCount > 0) ? TopForBottom(wCount - 1) : 0;
        if (wMaxTop > 0) {
            const SkScalar wPage = std::max(SkScalar(1), SkScalar(wCount - wMaxTop));
            m_VertScrollBar->Visible(true);
            // Size the bar before the thumb math, which reads its pixel track.
            PlaceScrollBar();
            m_VertScrollBar->Step(1);
            m_VertScrollBar->Page(wPage);
            m_VertScrollBar->Total(wMaxTop + wPage);
            if (m_Top > wMaxTop) m_Top = wMaxTop;
            if (m_Top < 0) m_Top = 0;
            m_VertScrollBar->Position(m_Top);
        } else {
            m_VertScrollBar->Visible(false);
            m_Top = 0;
        }
    }

    void tTreeView::ApplyFormat() {
        tWidget::ApplyFormat();
        tString wItemId = StyleId();
        if (!wItemId.empty()) {
            wItemId += ".item";
        }
        m_ItemCss.InitFormat(Window()->FormatRoot(), StyleClass(), wItemId, "item", ScreenScope());
        m_ItemCss.Inherit(Format());
        BuildRows();
        SetScrollBar();
    }

    // Interface UI ===========================================================
    tBool tTreeView::onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        tWidget::onMouseDown(sX, sY, sModifierKey);
        SyncRows();
        SkRect wRect;
        const tInt wRow = RowAt(wRect, sX, sY);
        if (wRow < 0) {
            return(true);
        }
        tTreeViewItem* wItem = m_Rows[wRow];
        // The triangle folds or unfolds, and leaves the highlight alone.
        if (!wItem->m_Children.empty()) {
            const SkRect wSlot = ToggleSlot(wItem, RowContent(wItem, wRect));
            if ((sX >= wSlot.fLeft) && (sX < wSlot.fRight)) {
                m_LastClickItem = nullptr;
                Toggle(wItem);
                return(true);
            }
        }
        // Second press on the same item within the delay is a double-click.
        const std::chrono::steady_clock::time_point wNow = std::chrono::steady_clock::now();
        const tBool wDouble = (wItem == m_LastClickItem) && ((wNow - m_LastClickTime) <= k_DoubleClickDelay);
        m_LastClickItem = wDouble ? nullptr : wItem;
        m_LastClickTime = wNow;

        const tInt wMod = static_cast<tInt>(sModifierKey);
        const tBool wCommand = ((wMod & static_cast<tInt>(skui::ModifierKey::kCommand)) != 0)
                || ((wMod & static_cast<tInt>(skui::ModifierKey::kControl)) != 0);
        const tBool wShift = (wMod & static_cast<tInt>(skui::ModifierKey::kShift)) != 0;
        if (m_Multi && wCommand) {
            ToggleItem(wItem);
        } else if (m_Multi && wShift) {
            SelectRange(wItem);
        } else {
            Select(wItem);
        }
        // A slot may have removed the item: it is only compared here.
        if (wDouble && (m_Select == wItem)) {
            Activate();
        }
        return(true);
    }

    tBool tTreeView::onMouseWheel(SkScalar sDelta, skui::ModifierKey sModifierKey) {
        SyncRows();
        const tInt wCount = tInt(m_Rows.size());
        const tInt wMaxTop = (wCount > 0) ? TopForBottom(wCount - 1) : 0;
        // Rows that fit stay put.
        if (wMaxTop <= 0) {
            return false;
        }
        if (sDelta < 0) {
            if (m_Top < wMaxTop) m_Top += 1;
        } else if (m_Top > 0) {
            m_Top -= 1;
        }
        m_VertScrollBar->Position(m_Top);
        InvalidateSelf();
        return true;
    }

    tBool tTreeView::onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) {
        if (sState != skui::InputState::kDown) {
            return(false);
        }
        SyncRows();
        if (m_Rows.empty()) {
            return(false);
        }
        // A primary hidden under a collapsed parent: the keys start from the row that stands for it.
        tTreeViewItem* wItem = ShownItem(m_Select);
        const tInt wRow = RowOf(wItem);
        const tInt wLast = tInt(m_Rows.size()) - 1;
        tBool wOk = false;

        switch (sKey) {
        case skui::Key::kDown: {
            SelectRow(std::min(wRow + 1, wLast));
            wOk = true;
            break;
        }
        case skui::Key::kUp: {
            SelectRow(std::max(wRow - 1, 0));
            wOk = true;
            break;
        }
        case skui::Key::kRight: {
            // Unfolds the item, then steps to its first child.
            if (wItem == nullptr) {
                break;
            }
            if (!wItem->m_Children.empty()) {
                if (!wItem->m_Expanded) {
                    Toggle(wItem);
                } else {
                    SelectRow(wRow + 1);
                }
            }
            wOk = true;
            break;
        }
        case skui::Key::kLeft: {
            // Folds the item, then steps to its parent.
            if (wItem == nullptr) {
                break;
            }
            if (!wItem->m_Children.empty() && wItem->m_Expanded) {
                Toggle(wItem);
            } else if (wItem->m_Parent != nullptr) {
                SelectRow(RowOf(wItem->m_Parent));
            }
            wOk = true;
            break;
        }
        case skui::Key::kOK: {
            Activate();
            wOk = true;
            break;
        }
        default: break;
        }
        if (wOk) InvalidateSelf();

        return(wOk);
    }

    tBool tTreeView::onResize(SkScalar sWidth, SkScalar sHeight) {
        tWidget::onResize(sWidth, sHeight);
        BuildRows();
        SetScrollBar();
        return(true);
    }

    void tTreeView::onScrollVertical(tWidget* sSender, SkScalar& sPosition) {
        m_Top = tInt(sPosition);
        InvalidateSelf();
    }

    void tTreeView::PaintRow(SkCanvas* sCanvas, tTreeViewItem* sItem, SkRect sRow) {
        const SkRect wContent = RowContent(sItem, sRow);
        tFormatCss* wFormat = m_ItemCss.Format();
        m_ItemText.SetFormat(wFormat, Zoom());
        // DrawBorder leaves a clip on the content box.
        sCanvas->save();
        m_ItemCss.DrawBorder(sCanvas);
        sCanvas->restore();

        SkAutoCanvasRestore wRestore(sCanvas, true);
        sCanvas->clipRect(sRow);

        // Triangle: it points right over hidden children, down over shown ones.
        const SkRect wSlot = ToggleSlot(sItem, wContent);
        if (!sItem->m_Children.empty()) {
            const SkScalar wHalf = k_ToggleSize * std::min(wSlot.width(), wSlot.height());
            const SkScalar wX = wSlot.centerX();
            const SkScalar wY = wSlot.centerY();
            SkPathBuilder wTriangle;
            if (sItem->m_Expanded) {
                wTriangle.moveTo(wX - wHalf, wY - wHalf * 0.75f);
                wTriangle.lineTo(wX + wHalf, wY - wHalf * 0.75f);
                wTriangle.lineTo(wX, wY + wHalf * 0.75f);
            } else {
                wTriangle.moveTo(wX - wHalf * 0.75f, wY - wHalf);
                wTriangle.lineTo(wX + wHalf * 0.75f, wY);
                wTriangle.lineTo(wX - wHalf * 0.75f, wY + wHalf);
            }
            wTriangle.close();
            SkPaint wPaint;
            wPaint.setAntiAlias(true);
            wPaint.setStyle(SkPaint::kFill_Style);
            // Same color as the label.
            wPaint.setColor((wFormat != nullptr) ? SkColor(wFormat->Color().Color()) : SK_ColorBLACK);
            sCanvas->drawPath(wTriangle.detach(), wPaint);
        }

        // What follows the triangle: the image, then the label.
        SkRect wItemRect = wContent;
        wItemRect.fLeft = std::min(wSlot.fRight, wContent.fRight);
        SkRect wTextRect = wItemRect;
        // The image sits in a square on the left. ItemPaint draws it; the label starts after.
        if (sItem->m_Svg != "") {
            SkScalar wSide = std::min(wItemRect.height(), wItemRect.width());
            // Icons stay 24px. A tall row must not stretch them.
            SkScalar wMax = 24 * Zoom();
            if (wMax < 1) {
                wMax = 24;
            }
            if (wSide > wMax) {
                wSide = wMax;
            }
            const SkScalar wTop = wItemRect.fTop + (wItemRect.height() - wSide) * 0.5f;
            const SkRect wIcon = SkRect::MakeXYWH(wItemRect.fLeft, wTop, wSide, wSide);
            wTextRect.fLeft = std::min(wIcon.fRight + k_IconGap * Zoom(), wItemRect.fRight);
            if (ItemPaint.Empty()) {
                Window()->ResourceRoot()->PaintSvg(sItem->m_Svg, sCanvas, wIcon);
            }
        }
        ItemPaint.Emit(this, sItem, sCanvas, wItemRect);
        if (!sItem->m_Label.empty()) {
            SkScalar wTotalSize = 0;
            m_ItemText.Rect(wTextRect);
            m_ItemText.GetTextRunAdvances(sItem->m_Label, nullptr, wTotalSize);
            m_ItemText.DrawText(sCanvas, sItem->m_Label);
        }
    }

    void tTreeView::onPaint(SkCanvas* sCanvas) {
        SyncRows();
        // DrawBorder clips to the padding box and would slice a row border that sits on that edge.
        sCanvas->save();
        tWidget::onPaint(sCanvas);
        sCanvas->restore();

        const SkRect wClient = ClientPadding();
        // The margin box includes the tree border, so the row border just inside it stays whole.
        sCanvas->clipRect(m_DelegateCss.MarginRect());

        SkScalar wPos = wClient.fTop;
        for (tInt wRow = m_Top; wRow < tInt(m_Rows.size()); ++wRow) {
            tTreeViewItem* wItem = m_Rows[wRow];
            const SkScalar wHeight = RowHeight(wItem);
            // A row cut by the bottom edge is not painted, except the first.
            if ((wRow != m_Top) && (wPos + wHeight > wClient.fBottom)) {
                break;
            }
            PaintRow(sCanvas, wItem, SkRect::MakeLTRB(wClient.fLeft, wPos, wClient.fRight, wPos + wHeight));
            wPos += wHeight;
        }
    }

}; // end of namespace SkUI
