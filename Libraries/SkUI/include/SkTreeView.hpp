//=============================================================================
// SKWidget TreeView
/**
 * @page SkTreeView
 * @par
 * @par SkTreeView shows items in a hierarchy. A row is indented under its
 * parent, and the triangle at its left folds or unfolds its children.
 *
 * <treeview id class width height indent="16">
 *     <item text="Body" svg="key" expanded="false">
 *         <item text="Head"/>
 *     </item>
 * </treeview>
 *
 * CSS: ".treeview" is the box, ".treeview.item" a row and
 * ".treeview.item:active" a highlighted row, as for the listbox.
 */
//=============================================================================
#ifndef SkTreeView_hpp
#define SkTreeView_hpp

#include "SkWidget.hpp"
#include "SkDelegateText.hpp"
#include "SkFormatCss.hpp"
#include "SkScrollBar.hpp"
#include "SkSignal.hpp"

#include <chrono>
#include <vector>

using namespace SkRoot;

namespace SkUI {

	class tTreeView;
	class tTreeViewItem;
	typedef std::vector<tTreeViewItem*> tVectorTreeViewItem;

	// Tree View Item =========================================================
	// Made by tTreeView::AddItem. It lives until RemoveItem, ClearItems or the
	// end of the tree: do not keep its pointer past those.
	class tTreeViewItem : public tClass {
	private:
		friend class tTreeView;

		tString			m_Label;
		// Resource key drawn at the left of the label. Empty draws nothing.
		tString			m_Svg;
		// Virtual Object Owner
		tVirtualClass*	m_Object;

		tTreeView*		m_Tree;
		// Null for a top-level item.
		tTreeViewItem*	m_Parent;
		tVectorTreeViewItem m_Children;
		// Children are shown. Kept on an item without children, for when it gets some.
		tBool			m_Expanded;

		tTreeViewItem(tTreeView* sTree, tTreeViewItem* sParent, tString sLabel, tVirtualClass* sObject);
		// Deletes the children and the object.
		~tTreeViewItem();
	public:
		tString Label();
		void Label(tString sLabel);
		// svg="key" on an <item>, or set from code. The key is a file in the svg folder.
		void Svg(tString sKey);
		tString Svg();
		tVirtualClass* Object();

		tTreeViewItem* Parent();
		tInt ChildCount();
		// Null when sIndex is out of range.
		tTreeViewItem* ChildAt(tInt sIndex);
		// 0 for a top-level item.
		tInt Depth();
		// Set through tTreeView::Expand and Collapse.
		tBool Expanded();
		// True when sAncestor is a parent of this item, at any level. False for the item itself.
		tBool IsUnder(tTreeViewItem* sAncestor);
	};

	// TreeView Widget ========================================================
	class tTreeView : public tWidget {
	protected:
		virtual tString InternalClass() override;
	private:
		// Top-level items, in order.
		tVectorTreeViewItem m_Roots;
		// Rows from top to bottom: the items whose parents are all expanded.
		// Out of date while m_RowsDirty is set. SyncRows() brings it back.
		tVectorTreeViewItem m_Rows;
		tBool			m_RowsDirty;

		// First row shown.
		tInt			m_Top;
		// Primary highlighted item. It may be hidden under a collapsed parent.
		tTreeViewItem*	m_Select;
		// Highlighted items besides m_Select, used when m_Multi is on.
		tVectorTreeViewItem m_Extra;
		// Command-click toggles a row, Shift-click selects the range. Off: one row.
		tBool			m_Multi;

		// Width of one level and of the triangle slot, before zoom.
		SkScalar		m_Indent;

		//! Widget Vertical ScrollBar
		tScrollBar*		m_VertScrollBar;

		// Format of a row: ".class.item", with :active for a highlighted row.
		tDelegateCss	m_ItemCss;
		tDelegateText	m_ItemText;

		// Double-click detection: previous press item and time.
		tTreeViewItem*	m_LastClickItem;
		std::chrono::steady_clock::time_point m_LastClickTime;

		void Init();
		void ReadItems(tXmlNode* sNode, tTreeViewItem* sParent);

		// The rows changed: they are rebuilt before the next paint or input.
		void RowsChanged();
		// Rebuilds m_Rows when it is out of date. True when it did.
		tBool BuildRows();
		void CollectRows(tVectorTreeViewItem& sItems);
		// BuildRows(), then the scroll bar when the rows changed.
		void SyncRows();
		// -1 when the item is hidden under a collapsed parent.
		tInt RowOf(tTreeViewItem* sItem);
		// sItem, or its nearest parent that has a row. Null for null.
		tTreeViewItem* ShownItem(tTreeViewItem* sItem);

		tBool Highlighted(tTreeViewItem* sItem);
		// Selects the item format for a row. Null when the tree has no format at all.
		tFormatCss* RowFormat(tTypeSelect sTypeSelect);
		SkScalar RowHeight(tTreeViewItem* sItem);
		// Content box of a row: sRow inside the margin, border and padding of the item format.
		SkRect RowContent(tTreeViewItem* sItem, SkRect sRow);
		// Where the triangle sits, in a row whose content box is sContent.
		SkRect ToggleSlot(tTreeViewItem* sItem, SkRect sContent);
		void PaintRow(SkCanvas* sCanvas, tTreeViewItem* sItem, SkRect sRow);
		// Row under a point, and its rect. -1 when there is none.
		tInt RowAt(SkRect& sRect, SkScalar sX, SkScalar sY);
		// First row that still shows sRow whole at the bottom.
		tInt TopForBottom(tInt sRow);
		// Scrolls so the row is inside the page. A row of -1 is ignored.
		void ScrollToRow(tInt sRow);

		// Single path for a selection change: updates m_Select, then notifies.
		void Select(tTreeViewItem* sItem);
		// Arrow keys: highlights the item of a row and scrolls to it.
		void SelectRow(tInt sRow);
		// Command-click: the item joins or leaves the highlight. The clicked item becomes the primary.
		void ToggleItem(tTreeViewItem* sItem);
		// Shift-click: every row from the primary through sItem, which becomes the primary.
		void SelectRange(tTreeViewItem* sItem);
		void NotifySelection();
		// Emits ItemActivated for the primary item, if any.
		void Activate();
		// The user folds or unfolds an item. Emits ItemToggled.
		void Toggle(tTreeViewItem* sItem);
		// Takes sItem and what is under it out of the highlight.
		void Forget(tTreeViewItem* sItem);
		void SetExpanded(tTreeViewItem* sItem, tBool sExpanded);
		void SetExpandedAll(tVectorTreeViewItem& sItems, tBool sExpanded);

		SkRect ClientPadding();
		// Fits the bar inside the tree border. The dock slot is the padding box, which is the wrong size.
		void PlaceScrollBar();
		void SetScrollBar();
	public:
		// Emitted when the highlight changes by a click, a key or SelectItem. The item is the
		// primary one. It is null only in a multi tree, when the last item leaves the highlight.
		tSignal<tTreeView*, tTreeViewItem*> ItemChanged;
		// Emitted on double-click or Enter on the primary item.
		tSignal<tTreeView*, tTreeViewItem*> ItemActivated;
		// Emitted when the user folds or unfolds an item: a click on its triangle, or the Left
		// and Right keys. Expanded() is the new state. Expand() and Collapse() do not emit it.
		tSignal<tTreeView*, tTreeViewItem*> ItemToggled;
		// Emitted for each visible row, after its background. sRect is the row content after
		// the indent and the triangle. When the item Svg() is set, the label starts after a
		// square of that height on the left: that square is where a slot paints the image.
		tSignal<tTreeView*, tTreeViewItem*, SkCanvas*, SkRect> ItemPaint;

		tTreeView();
		tTreeView(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tTreeView();

		// Adds an item after the last child of sParent, or after the last top-level item
		// when sParent is null. The item starts expanded and owns sObject.
		// Null when sParent is not in this tree: sObject then stays with the caller.
		tTreeViewItem* AddItem(tString sLabel, tVirtualClass* sObject = nullptr, tTreeViewItem* sParent = nullptr);
		// Deletes the item and everything under it. They leave the highlight without
		// ItemChanged. Do not call it from a handler of this tree with the item of the signal.
		void RemoveItem(tTreeViewItem* sItem);
		// Removes every item and the highlight. ItemChanged is not emitted. Do not call it from
		// a handler of this tree: the item that raised the signal is deleted.
		void ClearItems();

		tInt RootCount();
		// Null when sIndex is out of range.
		tTreeViewItem* RootAt(tInt sIndex);

		// Shows or hides the children of an item. Its highlighted children stay highlighted.
		void Expand(tTreeViewItem* sItem);
		void Collapse(tTreeViewItem* sItem);
		void ExpandAll();
		void CollapseAll();

		// The item under a point in the tree. sRow, when not null, receives the row rect.
		// Null when the point misses every row. Does not change the highlight.
		tTreeViewItem* ItemAt(SkScalar sX, SkScalar sY, SkRect* sRow = nullptr);

		// Highlights an item. Null and an item of another tree are ignored. ItemChanged is emitted.
		void SelectItem(tTreeViewItem* sItem);
		// Primary highlighted item, null when there is none.
		tTreeViewItem* SelectItem();
		// Turns range and toggle clicks on. Off by default.
		void Multi(tBool sOn) { m_Multi = sOn; }
		tBool Multi() const { return m_Multi; }
		// Highlighted items, the primary first. 0 when nothing is highlighted.
		tInt SelectionCount();
		tTreeViewItem* SelectionAt(tInt sAt);
		// Sets the highlight without emitting ItemChanged. sPrimary is SelectItem().
		// An empty list and a null primary clear it.
		void SetHighlighted(const tVectorTreeViewItem& sItems, tTreeViewItem* sPrimary);
		// Expands the parents of the primary item and scrolls so it is inside the page.
		void RevealSelect();

		// Width of one level, in pixels before zoom. 16 by default, 8 at least.
		void Indent(SkScalar sIndent);
		SkScalar Indent();

		void ReadXML(tXmlNode* sNode) override;
		tBool XmlChildrenConsumed() override;

		// The pseudo-class overload stays visible.
		using tWidget::ApplyFormat;
		virtual void ApplyFormat() override;

		virtual tBool onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;

		virtual tBool onMouseWheel(SkScalar sDelta, skui::ModifierKey sModifierKey) override;

		virtual tBool onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) override;

		tBool onResize(SkScalar sWidth, SkScalar sHeight) override;

		void onScrollVertical(tWidget* sSender, SkScalar& sPosition) override;

		virtual void onPaint(SkCanvas* sCanvas) override;
	};
} // end of namespace SkUI

#endif
