//=============================================================================
// SKWidget Element base of SkUI
/**
 * @page SkWidget 
 * @par
 * @par SkWidget defines the basic element of the user interface
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkWidget_hpp
#define SkWidget_hpp

// First include (#define SK_TRIVIAL_ABI [[clang::trivial_abi]] very important
#include "SkiaInclude.hpp"

#include "SkVisitor.hpp"

#include "SkDelegateCss.hpp"
#include "SkDelegatePos.hpp"
#include "SkMouseCursor.hpp"
#include "SkXmlNode.hpp"
#include "SkSignal.hpp"
#include "SkDrag.hpp"

using namespace SkRoot;
using namespace SkFormat;

namespace SkUI {

	enum class tTypeSelect {
		Normal = 0,
		Select,
		Hover
	};

	// Where a scroll gesture is: fingers on the device, then the momentum the
	// system keeps sending after they lift. None for a plain wheel mouse.
	enum class tScrollPhase : tByte {
		None,
		Began,
		Changed,
		Ended,
		MomentumBegan,
		MomentumChanged,
		MomentumEnded
	};

	class tWindow;

	// Kind of one XML attribute. Child elements (a list item, a menu) are not properties.
	enum class tPropertyKind : tByte {
		Text,
		Bool,
		Enum,
		Length,
		Number
	};

	// One property a widget accepts. m_Family groups it in the inspector.
	// m_Choices is "a|b|c" for an enum or a bool, else null.
	struct tPropertyDesc {
		const tChar*  m_Name;
		const tChar*  m_Family;
		tPropertyKind m_Kind;
		const tChar*  m_Choices;
	};

	inline void AddProperty(vector<tPropertyDesc>& sList, const tChar* sName, const tChar* sFamily, tPropertyKind sKind, const tChar* sChoices = nullptr) {
		tPropertyDesc wDesc = { sName, sFamily, sKind, sChoices };
		sList.push_back(wDesc);
	}

	class tWidget : public tClass {
		protected:
			tVisitor*      m_Visitor;

			tString			m_Id;
			tWidget*		m_Parent;

			// Unit  ===========================================================
			tUnitCss		m_UnitX;
			tUnitCss		m_UnitY;
			// XML right and bottom. Empty means the stylesheet inset still applies.
			tUnitCss		m_UnitRight;
			tUnitCss		m_UnitBottom;
			tUnitCss		m_UnitWidth;
			tUnitCss		m_UnitHeight;
			tUnitCss		m_MinWidth;
			tUnitCss		m_MaxWidth;
			tUnitCss		m_MinHeight;
			tUnitCss		m_MaxHeight;

			SkScalar		m_Zoom;

			// Pixels ========================================================== 
			SkPoint			m_Position;
			SkPoint			m_Size;

			SkRect			m_Padding;
					
			// Move & Size ====================================================
			tBool			m_Moved;
			tBool			m_Sized;
			SkPoint			m_LastPos;

			tBool			m_Focusable;
			tBool			m_Visible;
			tBool           m_Enabled;

			tBool           m_Movable;
			// Opt-in. A press that moves starts a drag. A drop target accepts it.
			tBool           m_DragSource;
			tBool           m_DropTarget;
			// Painted and clicked, but WidgetAt looks through it at the widgets below.
			tBool           m_HitThrough;
			// Pointer shape over this widget. Default inherits from the parent.
			tMouseCursor    m_MouseCursor;

			// A fixed child is pinned to the parent viewport: it is not offset by the
			// parent scroll, it stays out of the flow layout and is painted on top.
			tBool           m_Fixed;

			// Class ===========================================================
			tString			m_SubClass;
			tString			m_ChildStyleScope;
			tString			m_ScreenScope;

			// Delegate Css & Pos
			tDelegateCss   m_DelegateCss;
			tDelegatePos   m_DelegatePos;

			tSize			m_Order;

			SkPoint			m_Click;

			// Resource key of an svg drawn by this widget. Default reads nothing.
			// Called from ReadXML so a derived class does not parse the key itself.
			virtual void ReadSvg(tXmlNode* sNode);

			/// @brief      Get ScrollPos.
			/// @return		SkPoint
			virtual SkPoint ScrollPos();

			// Lays out the flow children inside sRect, formats them, then stacks
			// the block again. ApplyFormat calls it with the padding rect.
			void LayoutChildren(SkRect sRect);
		public:
			// Factory tag, and the CSS class when no class attribute is set.
			// A derived widget overrides it with the same text passed to RegisterWidget.
			virtual tString InternalClass();

			typedef vector<tWidget*> tVectorWidget;
			typedef tVectorWidget::iterator tIteratorWidget;

			typedef stack<tWidget*> tStackWidget;

			friend class tDelegatePos;
			friend class tDelegateCss;
		private:
			//! Vertor of Children
			tVectorWidget	m_ChildrenVector;

			// Recompute descendants after this widget's inherited fields change.
			void PropagateInherit();

			// position:fixed is painted from the window, not clipped by ancestors.
			void PaintFixed(SkCanvas* sCanvas, tWidget* sRoot);
			// This widget and its flow children, in local coordinates, for a drag preview.
			void PaintDragImage(SkCanvas* sCanvas);
			// Children in paint order. z-index layers sit above the document order.
			// position:fixed is left out: PaintFixed draws those from the window.
			void StackChildren(tVectorWidget& sOrder);
			// Deepest position:fixed widget under a window point. Null when none.
			tWidget* FixedAt(SkScalar sX, SkScalar sY);

			//! Vertor of Focusable for focus
			tVectorWidget  m_FocusableVector;

		public:		
			void TopChildren(tWidget* sWidget);

			void DrawDebug(SkCanvas* canvas);

		public:
			tWindow* Window();
		public:
			tWidget();
			tWidget(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable);

			virtual ~tWidget();

			void SetPositionAndSize();

			// Takes ownership. The previous visitor, if any, is deleted.
			void Visitor(tVisitor* sVisitor);
			tVisitor* Visitor();

			void Id(tString sId);
			tString Id();

			// First widget with this id, searching this widget then its children.
			tWidget* Find(tString sId);

			tString	SubClass();
			void SubClass(tString sSubClass);

			tString Class();

			// Style scope. Every widget below this one looks up its rules with this prefix
			// on the class and on the id: class "warning" is read from ".<scope>warning".
			// The widget itself is not scoped. A host that shows a user design inside its
			// own window uses it, so the CSS of the design cannot restyle the host.
			void ChildStyleScope(tString sScope);
			tString ChildStyleScope();

			// Scope that applies to this widget: the nearest ancestor's ChildStyleScope, or "".
			tString StyleScope();
			// Class() and Id() with the scope. These two are what the CSS lookup uses.
			tString StyleClass();
			tString StyleId();

			// Screen scope. A screen with its own <style> sets it on its root widget. Unlike
			// ChildStyleScope it adds to the lookup: the global rule is read first, then the
			// ".<scope>class" and "#<scope>id" rules of the screen overlay it. The widget
			// that holds the scope is included.
			void ScreenScope(tString sScope);
			tString ScreenScope();

			tWidget* Parent();
			tWidget* Parent(tByte sLevel);

			void X(SkScalar sX);
			SkScalar X();

			void Y(SkScalar sY);
			SkScalar Y();

			void Width(SkScalar sWidth);
			SkScalar Width();
			
			void Height(SkScalar sHeight);
			SkScalar Height();

			// CSS units from XML. A missing width or height stays none (auto).
			void UnitX(tUnitCss sUnit);
			void UnitY(tUnitCss sUnit);
			void UnitRight(tUnitCss sUnit);
			void UnitBottom(tUnitCss sUnit);
			void UnitWidth(tUnitCss sUnit);
			tUnitCss UnitWidth() { return m_UnitWidth; }
			void UnitHeight(tUnitCss sUnit);
			tUnitCss UnitHeight() { return m_UnitHeight; }

			// XML size bounds. An empty unit leaves that side open.
			void MinWidth(tUnitCss sUnit);
			tUnitCss MinWidth();
			void MaxWidth(tUnitCss sUnit);
			tUnitCss MaxWidth();
			void MinHeight(tUnitCss sUnit);
			tUnitCss MinHeight();
			void MaxHeight(tUnitCss sUnit);
			tUnitCss MaxHeight();
					

			void Focusable(tBool sFocusable);
			tBool Focusable();

			void Visible(tBool sVisible);
			tBool Visible();

			void Enabled(tBool sEnabled);
			tBool Enabled();
			// False when this widget or an ancestor is disabled. A disabled ancestor
			// blocks its descendants the way a disabled fieldset does.
			tBool IsEnabled();

			void Movable(tBool sMoveable);
			tBool Movable();

			// A press on this widget can become a drag once the pointer moves.
			void DragSource(tBool sSource);
			tBool DragSource();
			// This widget can receive a drop. The deepest target under the pointer wins.
			void DropTarget(tBool sTarget);
			tBool DropTarget();
			// Mouse events still reach this widget. WidgetAt does not, so a drag
			// and a hit test see the widget underneath.
			void HitThrough(tBool sThrough);
			tBool HitThrough();

			// The window calls these. DragPrepare runs from onDragStart, DragHover
			// from onDragOver, Dropped from onDrop. A slot may change Accepted.
			virtual tBool onDragStart(tDrag& sDrag);
			virtual tBool onDragOver(tDrag& sDrag, SkScalar sX, SkScalar sY);
			virtual void onDragLeave(tDrag& sDrag);
			virtual tBool onDrop(tDrag& sDrag, SkScalar sX, SkScalar sY);
			// Each paint while this widget is the drag source. sX and sY are the
			// pointer in window coordinates, and the canvas is the window canvas.
			// DragPaint draws the preview. With no slot, Widget() follows the
			// pointer, and otherwise Text() is drawn in a chip.
			virtual void onDragPaint(tDrag& sDrag, SkCanvas* sCanvas, SkScalar sX, SkScalar sY);

			tSignal<tWidget*, tDrag*> DragPrepare;
			tSignal<tWidget*, tDrag*> DragHover;
			tSignal<tWidget*, tDrag*> DragLeft;
			tSignal<tWidget*, tDrag*> Dropped;
			tSignal<tWidget*, tDrag*, SkCanvas*, SkScalar, SkScalar> DragPaint;

			// Pointer shape. XML attribute cursor="pointer|text|ew-resize|..." (CSS names).
			void MouseCursor(tMouseCursor sCursor);
			// The attribute, else the CSS cursor property of the current rule, else Default.
			tMouseCursor MouseCursor();
			// Shape at a point of the widget, in its coordinates. Default: MouseCursor().
			// A widget whose shape depends on the zone under the pointer overrides it.
			virtual tMouseCursor CursorAt(SkScalar sX, SkScalar sY);

			void Fixed(tBool sFixed);
			tBool Fixed();
			// Visible and not fixed: the child takes part in the parent layout.
			tBool InFlow();

			tColor BackGroundColor();
			tColor Color();

			tByte Alpha();

			SkScalar Zoom();
			void Zoom(SkScalar sZoom);
			
			SkPoint Position();
			void Position(SkPoint sPosition);

			SkPoint Size();
			void Size(SkPoint sSize);

			SkPoint	&Click();
			
			// Focus ===================================================================
			tWidget* GetNextFocus(tWidget* sWidget);
			tWidget* GetPrecFocus(tWidget* sWidget);
			// Visible focusable descendants in document order, this subtree included.
			void CollectFocusable(tVectorWidget& sVector);
			// Focusable widget after (+1) or before (-1) sWidget in this subtree, wrapping
			// at both ends. Null when the subtree has no focusable widget.
			tWidget* NextFocusInTree(tWidget* sWidget, tInt sDirection);
			// Called on every ancestor when the focus enters or leaves its subtree.
			// A group uses it to style all its children as one.
			virtual void onFocusWithin(tBool sWithin);
			// Same for the pointer: called on the hovered widget and its ancestors
			// when the hover enters or leaves their subtree.
			virtual void onHoverWithin(tBool sWithin);
			// Called on every ancestor when a descendant takes the focus. A scroll
			// view moves its content so the widget is inside the viewport.
			virtual void EnsureVisible(tWidget* sDescendant);
			// Pseudo-class a child returns to when neither hovered nor focused: "root",
			// or "focus" / "hover" inside a group that holds the focus or the pointer.
			virtual tString ChildRestingFormat();
			// The style a widget shows when it is neither pressed, hovered, nor focused.
			virtual tString RestingFormat();
			// Reapplies the resting style to every descendant that has a :focus or
			// :hover rule. The focused and the hovered widgets keep their own style.
			void RefreshRestingFormat();


			// Widget Children =========================================================
			tBool AddChildren(tWidget* sWidget);
			tBool DeleteChildren(tWidget* sWidget);
			// Child count and one child by index, in document order.
			tInt ChildrenCount();
			tWidget* ChildrenAt(tInt sIndex);
			// Moves sWidget into this parent. sIndex is the slot in document order,
			// counted after sWidget has been taken out. False when sWidget is this
			// parent or one of its ancestors.
			tBool PlaceChild(tWidget* sWidget, tInt sIndex);

			tBool ChangeParent(tWidget* sWidget);

			void  RenumOrder(tVectorWidget& sChildren);

			// Modal ===================================================================
			tBool HasChildrenModal();

			SkRect LocalBounds();
			SkRect PaddingRect();

            SkRect AbsoluteRect();
			SkRect AbsolutePaddingRect();

			// Format ==================================================================
			void SetMarginBorderAndPadding();

			tFormatCss* Format();

			// Background painted over the stylesheet. A shared rule is not written.
			void TintBackground(tColor sColor);

			// Keep one axis inside min-width/max-width or min-height/max-height.
			// sWidth selects the horizontal axis. sParent is the containing block, in layout pixels.
			SkScalar ClampAxis(SkScalar sSize, SkScalar sParent, tBool sWidth);

			// Text contribution of a leaf, in layout pixels. Containers return 0.
			virtual void IntrinsicText(SkScalar& sWidth, SkScalar& sHeight);

			virtual void ApplyFormat();

			// Lays out this widget after its content changed (child added, moved, removed or resized).
			// A widget with an auto width or height gets its size from its parent, so the layout
			// climbs to the first ancestor whose size does not depend on its content.
			void ApplyFormatUp();

			// If a direct child has a pixel width, the native window adopts it.
			void AdoptWindowWidth();

			virtual void  ApplyFormat(tString sKey, tBool sInvalidate=true);
			// Pointer left a widget that was showing :hover.
			virtual void DropHoverFormat();
			tBool HasSpeudoClass(tString sKey);

			// Position ================================================================
			void SetChildrenPos();

			//! Coord global root
			void PointGlobalToChild(SkScalar sX, SkScalar sY, SkPoint& sPoint);
			void PointChildToGlobal(SkScalar sX, SkScalar sY, SkPoint& sPoint);

			// Draw
			void Invalidate();
            void InvalidateSelf();
			// Drops this widget's window timer and those of its descendants.
			// ApplyFormat may register them again the next time the tree is shown.
			void ReleaseTimers();
			void InvalidateWidthChildren();
       
			void Hide();
			void Show();


			void Display(tDisplay sDisplay);
			void Layout(tLayout sLayout);
			void FlexDirection(tFlexDirection sDirection);
			void FlexWrap(tBool sWrap);
			void JustifyContent(tJustifyContent sJustify);
			void AlignItems(tAlignItems sAlign);
			// XML: gap="8px" sets both, row-gap and column-gap one of them.
			void Gap(tUnitCss sGap);
			void RowGap(tUnitCss sGap);
			void ColumnGap(tUnitCss sGap);
			// Grid container. XML: grid-template-columns="120px 1fr auto repeat(2, 80px) minmax(100px, 1fr)".
			void GridTemplateColumns(const tGridTracks& sTracks);
			void GridTemplateRows(const tGridTracks& sTracks);
			void JustifyItems(tAlignItems sAlign);
			void AlignContent(tAlignItems sAlign);
			// Grid item. XML: grid-column="2", "2 / 4", "span 2", "2 / span 3", "1 / -1". Start 0 is auto.
			// A negative end counts the lines from the end of the template (-1 is the last one)
			// and replaces the span once the grid knows its tracks.
			void GridColumn(tInt sStart, tInt sSpan = 1, tInt sEnd = 0);
			void GridRow(tInt sStart, tInt sSpan = 1, tInt sEnd = 0);
			tDisplay Display();

			// "120px 1fr auto repeat(2, 80px) minmax(100px, 1fr)". Unknown words are auto.
			static tGridTracks GridTracksFromText(const tChar* sText);
			// "2", "2 / 4", "span 2", "2 / span 3", "1 / -1". Start 0 is auto, span is at least 1,
			// sEnd is the negative end line or 0.
			static void GridPlacementFromText(const tChar* sText, tInt& sStart, tInt& sSpan, tInt& sEnd);

			// "12px", "2cm", "50%". Null, empty or "auto" does not exist (unit none). 0px is a real zero.
			static tUnitCss UnitFromText(const tChar* sText);

			// Common attributes, then the child elements.
			// A derived class calls tWidget::ReadXML, then reads its own attributes.
			virtual void ReadXML(tXmlNode* sNode);

			// Attributes this class reads, after the base class ones. A derived class
			// calls the base, then AddProperty for its own names.
			virtual void Properties(vector<tPropertyDesc>& sList);
			// Current value of one property. False when this class does not own the name.
			virtual tBool PropertyText(const tChar* sName, tString& sValue);
			// Writes one property from the text the inspector edited. False when the name is unknown.
			virtual tBool SetPropertyText(const tChar* sName, const tString& sValue);
			// True when this class keeps the child elements (a list and its Item rows).
			virtual tBool XmlChildrenConsumed();

			// Interface UI ============================================================
			virtual tBool onChar(SkUnichar sChar, skui::ModifierKey sModifierKey);
			virtual tBool onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey);

			// Key is delivered before onKey, from the focused widget up through its parents.
			// A slot sets *sHandled to consume the key: onKey does not run, and Tab does not move the focus.
			tSignal<tWidget*, skui::Key, skui::InputState, skui::ModifierKey, tBool*> Key;
			// A typed character on the focused widget, before onChar. *sHandled skips onChar.
			tSignal<tWidget*, SkUnichar, skui::ModifierKey, tBool*> Char;
			
			virtual tBool onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey);
			virtual tBool onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey);
			virtual tBool onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey);
			
			virtual tBool onMouseWheel(SkScalar sDelta, skui::ModifierKey sModifierKey);
			// Two-axis scroll. sPixels: the deltas are pixels (trackpad, Magic Mouse);
			// otherwise wheel notches. Same sign convention as onMouseWheel. The
			// phase events (Began, Ended...) may come with zero deltas.
			virtual tBool onMouseScroll(SkScalar sDeltaX, SkScalar sDeltaY, tBool sPixels, tScrollPhase sPhase, skui::ModifierKey sModifierKey);
			virtual tBool onTouch(intptr_t owner, skui::InputState, SkScalar x, SkScalar y);
			
			// Platform-detected gesture events
			virtual tBool onFling(skui::InputState sState);
			virtual tBool onPinch(skui::InputState sState, SkScalar  sScale, SkScalar  ssX, SkScalar  sY);
			virtual tBool onUIStateChanged(const SkString& sStateName, const SkString& sStateValue);
			virtual void onPrePaint(SkCanvas* sCanvas);
			virtual void onPaint(SkCanvas* sCanvas);
			virtual tBool onResize(SkScalar sWidth, SkScalar sHeight);

			virtual void onTimer();

			virtual void onGetFocus();
			virtual void onLoseFocus();

			virtual void onScrollVertical(tWidget* sSender,SkScalar& sPosition);
			virtual void onScrollHorizontal(tWidget* sSender, SkScalar& sPosition);

			virtual void onSetValue(tWidget* sSender, SkScalar& sPosition);

			virtual void onInertia(SkScalar sX, SkScalar sY);

			tBool DelegatePaint(SkCanvas* sCanvas);
			tBool MouseEvent(SkScalar sX, SkScalar sY, skui::InputState sState, skui::ModifierKey sKey);

			virtual tBool DelegateMouseEvent(SkScalar x, SkScalar y, skui::InputState sState, skui::ModifierKey sKey);
			// Deepest visible widget under a point in this widget's coordinates. Null when the point misses.
			tWidget* WidgetAt(SkScalar sX, SkScalar sY);
	};

	

} // end of namespace SkUI

#endif
