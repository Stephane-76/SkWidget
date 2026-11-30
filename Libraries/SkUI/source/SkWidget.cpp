//=============================================================================
// SKWidget Element base of SkUI
/**
 * @page SkWidget
 * @par
 * @par SkWidget defines the basic element of the user interface
 */
 //! Class ancestor of all classes
//=============================================================================
#include "../include/SkWidget.hpp"
#include "../include/SkWidgetFactory.hpp"
#include "../include/SkWindow.hpp"

#include <algorithm>
#include <cstdlib>

using namespace SkRoot;

namespace SkUI {


#ifdef _DEBUG
	const tString	k_IdDebug = "Cursor";
#endif

	tWidget::tWidget() : tClass(),
		m_Visitor(),
		m_Id(""),
		m_Parent(nullptr),
		m_UnitX(),
		m_UnitY(),
		m_UnitRight(),
		m_UnitBottom(),
		m_UnitWidth(),
		m_UnitHeight(),
		m_MinWidth(),
		m_MaxWidth(),
		m_MinHeight(),
		m_MaxHeight(),
		m_Zoom(1),
		m_Position{ 0,0 },
		m_Size{ 0,0 },
		m_Padding{ 0,0,0,0 },
		m_Moved(false),
		m_Sized(false),
		m_LastPos{ 0,0 },
		m_Focusable(true),
		m_Visible(true),
		m_Enabled(true),
		m_Movable(false),
		m_DragSource(false),
		m_DropTarget(false),
		m_HitThrough(false),
		m_MouseCursor(tMouseCursor::Default),
		m_Fixed(false),
		m_SubClass(""),
		m_Order(0),
		m_Click{ 0,0 }
		 {}

	tWidget::tWidget(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable) :
		tClass(),
		m_Visitor(),
		m_Id(sId),
		m_Parent(nullptr),
		m_UnitX(sUnitX),
		m_UnitY(sUnitY),
		m_UnitRight(),
		m_UnitBottom(),
		m_UnitWidth(sUnitWidth),
		m_UnitHeight(sUnitHeight),
		m_MinWidth(),
		m_MaxWidth(),
		m_MinHeight(),
		m_MaxHeight(),
		m_Zoom(1),
		m_Position{ 0,0 },
		m_Size{ 0,0 },
		m_Padding{ 0,0,0,0 },
		m_Moved(false),
		m_Sized(false),
		m_LastPos{ 0,0 },
		m_Focusable(sFocusable),
		m_Visible(true),
		m_Enabled(true),
		m_Movable(false),
		m_DragSource(false),
		m_DropTarget(false),
		m_HitThrough(false),
		m_MouseCursor(tMouseCursor::Default),
		m_Fixed(false),
		m_SubClass(""),
		m_Order(0),
		m_Click{ 0,0 } {
		m_DelegatePos.m_Display = sDisplay;
		SetPositionAndSize();
	}

	tWidget::~tWidget() {
		tWindow* wWindow = tWindow::Instance();
		if (wWindow != nullptr) {
			// Before the children go: a timer or the caret must not keep this pointer.
			wWindow->DetachWidget(this);
		}
		if (m_Visitor != nullptr) delete(m_Visitor);
		for (auto wChildren : m_ChildrenVector) {
			delete(wChildren);
		}
	}

	void tWidget::SetPositionAndSize() {
        m_Position.fX = m_UnitX.Pixels() * Zoom();
        m_Position.fY = m_UnitY.Pixels() * Zoom();
        m_Size.fX = m_UnitWidth.Pixels() * Zoom();
        m_Size.fY = m_UnitHeight.Pixels()  * Zoom();

		this->onResize(m_Size.fX, m_Size.fY);
		assert((m_Size.fX >= 0) && (m_Size.fY >= 0));
	}

	tBool tWidget::HasChildrenModal() {
		tWidget* wModal = Window()->Modal();
		for (tIteratorWidget wIterator = m_ChildrenVector.begin(); wIterator != m_ChildrenVector.end(); wIterator++) {
			if (*wIterator == wModal ) {
				return((*wIterator)->HasChildrenModal());
			}
		}
		return(false);
	}

	SkRect tWidget::LocalBounds() {
		SkRect wRect{ 0,0,0,0 };
		wRect.setLTRB(0, 0, m_Size.fX, m_Size.fY);
		return(wRect);
	}

	SkRect tWidget::PaddingRect() {
		return(m_DelegateCss.PaddingRect());
	}

    SkRect tWidget::AbsoluteRect() {
        SkRect wRect = LocalBounds();
        SkPoint wPointTop;
        PointChildToGlobal(wRect.fLeft, wRect.fTop,wPointTop);
        SkPoint wPointBottom;
        PointChildToGlobal(wRect.fRight, wRect.fBottom, wPointBottom);
        wRect.fLeft = wPointTop.fX;
        wRect.fTop = wPointTop.fY;
        wRect.fRight = wPointBottom.fX;
        wRect.fBottom = wPointBottom.fY;

        return(wRect);
    }

	SkRect tWidget::AbsolutePaddingRect() {
		SkRect wRect = m_DelegateCss.PaddingRect();
		SkPoint wPointTop;
		PointChildToGlobal(wRect.fLeft, wRect.fTop,wPointTop);
		SkPoint wPointBottom;
		PointChildToGlobal(wRect.fRight, wRect.fBottom, wPointBottom);
        wRect.fLeft = wPointTop.fX / Zoom();
        wRect.fTop = wPointTop.fY / Zoom();
        wRect.fRight = wPointBottom.fX / Zoom();
        wRect.fBottom = wPointBottom.fY / Zoom();

        return(wRect);
	}


	void tWidget::TopChildren(tWidget* sWidget) {
		if (m_Parent != nullptr) {
			m_Parent->TopChildren(this);
		}

		if (m_ChildrenVector.size() <= 1) return;
		tWidget* wLast = nullptr;
		for (tIteratorWidget wIterator = m_ChildrenVector.begin(); wIterator != m_ChildrenVector.end(); wIterator++) {
			if (*wIterator == sWidget) {
				wLast = *wIterator;
				m_ChildrenVector.erase(wIterator);
				break;
			}
		}
		if (wLast != nullptr) m_ChildrenVector.push_back(wLast);
	}

	tWindow* tWidget::Window() { return(tWindow::Instance()); }

	void tWidget::DrawDebug(SkCanvas* canvas) {
		tStringStream wStringStream;
		tWidget* wCapture = Window()->Capture();
		if (wCapture != nullptr) wStringStream << wCapture->Id() << "..";
		wStringStream << " X=[" << m_Click.fX << "] Y=[" << m_Click.fY << "]";
		wStringStream << "{" << m_Position.fX;
		wStringStream << "," << m_Position.fY;
		wStringStream << "," << m_Size.fX;
		wStringStream << "," << m_Size.fY;
		wStringStream << "}";

		tString wString = wStringStream.str();

		SkPaint text_paint;
		text_paint.setAntiAlias(true);
		text_paint.setColor(0xFF000000);
		/*
		SkFont font;
		font.setSize(18);
		canvas->drawSimpleText(str, strlen(str), SkTextEncoding::kUTF8, 20 + w / 4,
			20 + h / 2, font, text_paint);

		tString xPoint = "X";
		canvas->drawSimpleText(xPoint.c_str(), strlen(xPoint.c_str()), SkTextEncoding::kUTF8, m_Click.fX,
			m_Click.fY, font, text_paint);
			*/
	}

	// The widget owns its visitor: replacing it frees the previous one.
	void tWidget::Visitor(tVisitor* sVisitor) {
		if (m_Visitor == sVisitor) {
			return;
		}
		if (m_Visitor != nullptr) {
			delete(m_Visitor);
		}
		m_Visitor = sVisitor;
		if (m_Visitor != nullptr) {
			m_Visitor->Owner(this);
		}
	}
	tVisitor* tWidget::Visitor() { return(m_Visitor); }

	void tWidget::Id(tString sId) { m_Id = sId; }
	tString tWidget::Id() { return(m_Id); }

	tWidget* tWidget::Find(tString sId) {
		if (m_Id == sId) {
			return this;
		}
		for (auto wChild : m_ChildrenVector) {
			tWidget* wFound = wChild->Find(sId);
			if (wFound != nullptr) {
				return wFound;
			}
		}
		return nullptr;
	}

	tString tWidget::InternalClass() { return("widget"); }

	void tWidget::ReadSvg(tXmlNode* /*sNode*/) {}

	SkPoint tWidget::ScrollPos() { return(SkPoint{ 0, 0 }); }

	tString	tWidget::SubClass() { return(m_SubClass); }
	void tWidget::SubClass(tString sSubClass) { m_SubClass = sSubClass; }

	tString tWidget::Class() {
		if (m_SubClass != "") {
			return(m_SubClass);
		}
		return(InternalClass());
	}

	void tWidget::ChildStyleScope(tString sScope) { m_ChildStyleScope = sScope; }
	tString tWidget::ChildStyleScope() { return(m_ChildStyleScope); }

	void tWidget::ScreenScope(tString sScope) { m_ScreenScope = sScope; }

	tString tWidget::ScreenScope() {
		for (tWidget* wWidget = this; wWidget != nullptr; wWidget = wWidget->m_Parent) {
			if (!wWidget->m_ScreenScope.empty()) {
				return(wWidget->m_ScreenScope);
			}
		}
		return(tString());
	}

	tString tWidget::StyleScope() {
		for (tWidget* wParent = m_Parent; wParent != nullptr; wParent = wParent->m_Parent) {
			if (!wParent->m_ChildStyleScope.empty()) {
				return(wParent->m_ChildStyleScope);
			}
		}
		return(tString());
	}

	tString tWidget::StyleClass() {
		tString wClass = Class();
		tString wScope = StyleScope();
		if (wScope.empty()) {
			return(wClass);
		}
		// "a b" is two classes: each one has the prefix. "menu.item" stays one token.
		tString wOut;
		tBool wStart = true;
		for (tChar wChar : wClass) {
			tBool wSpace = (wChar == ' ') || (wChar == '\t') || (wChar == '\n') || (wChar == '\r');
			if (!wSpace && wStart) {
				wOut += wScope;
			}
			wOut += wChar;
			wStart = wSpace;
		}
		return(wOut);
	}

	tString tWidget::StyleId() {
		if (m_Id.empty()) {
			return(m_Id);
		}
		return(StyleScope() + m_Id);
	}

	tWidget* tWidget::Parent() { return(m_Parent); }
	tWidget* tWidget::Parent(tByte sLevel) {
		tWidget* wWidget = m_Parent;
		while (sLevel>0) {
			if (wWidget == nullptr) return(nullptr);
			wWidget = wWidget->m_Parent;
			sLevel--;
		}
		return(wWidget);
	}

	void tWidget::X(SkScalar sX) { m_Position.fX = sX; }
	SkScalar tWidget::X() { return(m_Position.fX); }

	void tWidget::Y(SkScalar sY) { m_Position.fY = sY; }
	SkScalar tWidget::Y() { return(m_Position.fY); }

	void tWidget::Width(SkScalar sWidth) { m_Size.fX = sWidth; assert(m_Size.fX >= 0); }
	SkScalar tWidget::Width() { return(m_Size.fX);	}

	void tWidget::Height(SkScalar sHeight) { m_Size.fY = sHeight;	assert(m_Size.fY >= 0); }
	SkScalar tWidget::Height() { return(m_Size.fY); }

	void tWidget::UnitX(tUnitCss sUnit) {
		m_UnitX = sUnit;
		SetPositionAndSize();
	}

	void tWidget::UnitY(tUnitCss sUnit) {
		m_UnitY = sUnit;
		SetPositionAndSize();
	}

	void tWidget::UnitRight(tUnitCss sUnit) {
		m_UnitRight = sUnit;
	}

	void tWidget::UnitBottom(tUnitCss sUnit) {
		m_UnitBottom = sUnit;
	}

	void tWidget::UnitWidth(tUnitCss sUnit) {
		m_UnitWidth = sUnit;
		SetPositionAndSize();
	}

	void tWidget::UnitHeight(tUnitCss sUnit) {
		m_UnitHeight = sUnit;
		SetPositionAndSize();
	}
		
	void tWidget::Focusable(tBool sFocusable) { m_Focusable = sFocusable; }
	tBool tWidget::Focusable() { return(m_Focusable); }

	void tWidget::Visible(tBool sVisible) { m_Visible = sVisible; }
	// display:none counts as hidden everywhere (layout, drawing, hit testing, focus), but
	// m_Visible keeps what the XML or the code wrote: the rule never overwrites it.
	tBool tWidget::Visible() { return(m_Visible && !m_DelegatePos.DisplayNone()); }

	void tWidget::Enabled(tBool sEnabled) {
		if (m_Enabled == sEnabled) {
			return;
		}
		m_Enabled = sEnabled;
		tWindow* wWindow = Window();
		if ((wWindow != nullptr) && !sEnabled && (wWindow->Focus() == this)) {
			tWidget* wNext = nullptr;
			if (m_Parent != nullptr) {
				wNext = m_Parent->NextFocusInTree(this, 1);
			}
			if (wNext == this) {
				wNext = nullptr;
			}
			wWindow->Focus(wNext);
		}
		if (Format() != nullptr) {
			ApplyFormat(RestingFormat());
		}
	}
	tBool tWidget::Enabled() { return(m_Enabled); }
	tBool tWidget::IsEnabled() {
		for (tWidget* wWidget = this; wWidget != nullptr; wWidget = wWidget->Parent()) {
			if (!wWidget->m_Enabled) {
				return(false);
			}
		}
		return(true);
	}

	void tWidget::Fixed(tBool sFixed) { m_Fixed = sFixed; }
	tBool tWidget::Fixed() { return(m_Fixed); }
	tBool tWidget::InFlow() {
		if (!Visible() || m_Fixed) return(false);
		// absolute and fixed are placed on their own and do not take a slot.
		tPositionCss wPosition = m_DelegatePos.m_PositionCss;
		return(wPosition != tPositionCss::Absolute && wPosition != tPositionCss::Fixed);
	}

	void tWidget::Movable(tBool sMoveable) { m_Movable = sMoveable; }
	tBool tWidget::Movable() { return m_Movable; }

	void tWidget::DragSource(tBool sSource) { m_DragSource = sSource; }
	tBool tWidget::DragSource() { return m_DragSource; }
	void tWidget::DropTarget(tBool sTarget) { m_DropTarget = sTarget; }
	tBool tWidget::DropTarget() { return m_DropTarget; }
	void tWidget::HitThrough(tBool sThrough) { m_HitThrough = sThrough; }
	tBool tWidget::HitThrough() { return m_HitThrough; }

	tBool tWidget::onDragStart(tDrag& sDrag) {
		sDrag.Source(this);
		sDrag.Accepted(m_DragSource);
		if (m_DragSource && (sDrag.Kind() == "")) {
			sDrag.Kind("widget");
			sDrag.Text(m_Id);
		}
		DragPrepare.Emit(this, &sDrag);
		return sDrag.Accepted();
	}

	tBool tWidget::onDragOver(tDrag& sDrag, SkScalar sX, SkScalar sY) {
		sDrag.Hover(sX, sY);
		sDrag.Accepted(m_DropTarget);
		DragHover.Emit(this, &sDrag);
		return sDrag.Accepted();
	}

	void tWidget::onDragLeave(tDrag& sDrag) {
		DragLeft.Emit(this, &sDrag);
	}

	tBool tWidget::onDrop(tDrag& sDrag, SkScalar sX, SkScalar sY) {
		sDrag.Drop(sX, sY);
		Dropped.Emit(this, &sDrag);
		return true;
	}

	void tWidget::PaintDragImage(SkCanvas* sCanvas) {
		if (!Visible() || (sCanvas == nullptr)) {
			return;
		}
		onPaint(sCanvas);
		for (auto wChild : m_ChildrenVector) {
			if ((wChild == nullptr) || !wChild->Visible() || wChild->Fixed()) {
				continue;
			}
			sCanvas->save();
			SkPoint wPos = wChild->Position();
			sCanvas->translate(wPos.fX, wPos.fY);
			wChild->PaintDragImage(sCanvas);
			sCanvas->restore();
		}
	}

	void tWidget::onDragPaint(tDrag& sDrag, SkCanvas* sCanvas, SkScalar sX, SkScalar sY) {
		if (sCanvas == nullptr) {
			return;
		}
		// A slot owns the preview. The default below is only the fallback.
		if (!DragPaint.Empty()) {
			DragPaint.Emit(this, &sDrag, sCanvas, sX, sY);
			return;
		}
		tWidget* wMoved = sDrag.Widget();
		if (wMoved != nullptr) {
			SkRect wAbs = wMoved->AbsoluteRect();
			SkScalar wLeft = sX - (sDrag.PressX() - wAbs.fLeft);
			SkScalar wTop = sY - (sDrag.PressY() - wAbs.fTop);
			sCanvas->save();
			sCanvas->translate(wLeft, wTop);
			wMoved->PaintDragImage(sCanvas);
			sCanvas->restore();
			return;
		}
		tString wLabel = sDrag.Text();
		if (wLabel == "") {
			return;
		}
		SkScalar wZoom = Zoom();
		if (wZoom <= 0) {
			wZoom = 1;
		}
		SkRect wRect = SkRect::MakeXYWH(sX - 12 * wZoom, sY - 12 * wZoom, 160 * wZoom, 32 * wZoom);
		SkPaint wFill;
		wFill.setAntiAlias(true);
		wFill.setColor(SkColorSetARGB(210, 232, 238, 246));
		sCanvas->drawRoundRect(wRect, 4 * wZoom, 4 * wZoom, wFill);
		SkPaint wStroke;
		wStroke.setStyle(SkPaint::kStroke_Style);
		wStroke.setStrokeWidth(wZoom);
		wStroke.setAntiAlias(true);
		wStroke.setColor(SkColorSetARGB(255, 26, 115, 232));
		sCanvas->drawRoundRect(wRect, 4 * wZoom, 4 * wZoom, wStroke);
		SkFont wFont;
		wFont.setEdging(SkFont::Edging::kSubpixelAntiAlias);
		wFont.setSize(14 * wZoom);
		if ((Window() != nullptr) && (Window()->FontMgr() != nullptr)) {
			wFont.setTypeface(sk_sp<SkTypeface>(Window()->FontMgr()->matchFamilyStyle("Arial", SkFontStyle())));
		}
		SkPaint wInk;
		wInk.setAntiAlias(true);
		wInk.setColor(SkColorSetARGB(255, 26, 26, 26));
		sCanvas->drawSimpleText(wLabel.c_str(), wLabel.size(), SkTextEncoding::kUTF8,
			wRect.fLeft + 8 * wZoom, wRect.centerY() + wFont.getSize() * 0.35f, wFont, wInk);
	}

	void tWidget::MouseCursor(tMouseCursor sCursor) { m_MouseCursor = sCursor; }
	tMouseCursor tWidget::MouseCursor() {
		if (m_MouseCursor != tMouseCursor::Default) {
			return(m_MouseCursor);
		}
		// The CSS rule of the current state: .splitter { cursor: col-resize; }
		tFormatCss* wFormat = m_DelegateCss.Format();
		if ((wFormat != nullptr) && (wFormat->CursorCss() != tCursorCss::NotSet)) {
			return(MouseCursorFromText(CursorCssName(wFormat->CursorCss())));
		}
		return(tMouseCursor::Default);
	}
	tMouseCursor tWidget::CursorAt(SkScalar, SkScalar) { return(MouseCursor()); }

	tColor tWidget::BackGroundColor() {
		tFormatCss* wFormat = m_DelegateCss.Format();
		if (wFormat) {
			if (!wFormat->BackgroundColor().NotUse()) {
				return(wFormat->BackgroundColor().Color());
			}
		}
		return(tColor(t_Color::White));
	}

	tColor tWidget::Color() {
		tFormatCss* wFormat = m_DelegateCss.Format();
		if (wFormat) {
			if (!wFormat->Color().NotUse()) {
				return(wFormat->Color().Color());
			}
		}
		return(tColor(t_Color::Black));
	}

	tByte tWidget::Alpha() {
		tFormatCss* wFormat = m_DelegateCss.Format();
		if (wFormat) {
			if (!wFormat->BackgroundColor().NotUse()) {
				return(wFormat->BackgroundColor().Opacity() * 255);
			}
		}
		return(tByte(255));
	}

	SkScalar tWidget::Zoom() {
		// Return Average od Window Zoom and Widget Zoom
		return((m_Zoom + Window()->Zoom()) / 2);
	};
	void tWidget::Zoom(SkScalar sZoom) {
		m_Zoom = sZoom;
	}

	SkPoint tWidget::Position() { return(m_Position); }
	void tWidget::Position(SkPoint sPosition) { m_Position = sPosition; }

	SkPoint tWidget::Size() { return(m_Size); };
	void tWidget::Size(SkPoint sSize) { 
		if (sSize.fX < 0) sSize.fX = 0;
		if (sSize.fY < 0) sSize.fY = 0;

		m_Size = sSize;
		//cout << "After -->" << sSize.fX << ":" << sSize.fY << endl;
		m_UnitWidth = tUnitCss(m_Size.fX, tUnitMetrics::pixels);
		m_UnitHeight = tUnitCss(m_Size.fY, tUnitMetrics::pixels);
	};


	SkPoint&	tWidget::Click() { return(m_Click); }
	

	tWidget* tWidget::GetNextFocus(tWidget* sWidget) {
		if (m_FocusableVector.empty()) return(nullptr);
		tBool wNext = false;
		for (auto wWidget : m_FocusableVector) {
			if (wNext) return(wWidget);
			if (wWidget == sWidget) {
				wNext = true;
			}
		}
		if (wNext) {
			return(*m_FocusableVector.begin());
		}
		return(nullptr);
	}
	tWidget* tWidget::GetPrecFocus(tWidget* sWidget) {
		if (m_FocusableVector.empty()) return(nullptr);
		tBool wPrec = false;
		for (auto wIterator = m_FocusableVector.rbegin(); wIterator != m_FocusableVector.rend(); wIterator++) {
			if (wPrec) return(*wIterator);
			if (*wIterator == sWidget) {
				wPrec = true;
			}
		}
		if (wPrec) {
			return(m_FocusableVector.back());
		}
		return(nullptr);
	}


	void tWidget::CollectFocusable(tVectorWidget& sVector) {
		if (!Visible()) {
			return;
		}
		if (m_Focusable && IsEnabled()) {
			sVector.push_back(this);
		}
		// TopChildren reorders the paint list; m_Order keeps the document order.
		tVectorWidget wChildren;
		RenumOrder(wChildren);
		for (auto wChild : wChildren) {
			wChild->CollectFocusable(sVector);
		}
	}

	tWidget* tWidget::NextFocusInTree(tWidget* sWidget, tInt sDirection) {
		tVectorWidget wVector;
		CollectFocusable(wVector);
		if (wVector.empty()) {
			return(nullptr);
		}
		tInt wCount = tInt(wVector.size());
		tInt wIndex = -1;
		for (tInt wInd = 0; wInd < wCount; wInd++) {
			if (wVector[wInd] == sWidget) {
				wIndex = wInd;
				break;
			}
		}
		// Focus outside the subtree (or none): start at the first or last one.
		if (wIndex == -1) {
			return(sDirection >= 0 ? wVector.front() : wVector.back());
		}
		wIndex = (wIndex + (sDirection >= 0 ? 1 : wCount - 1)) % wCount;
		return(wVector[wIndex]);
	}

	void tWidget::onFocusWithin(tBool sWithin) {}
	void tWidget::onHoverWithin(tBool sWithin) {}
	void tWidget::EnsureVisible(tWidget* sDescendant) {}

	tString tWidget::ChildRestingFormat() {
		if (m_Parent != nullptr) {
			return(m_Parent->ChildRestingFormat());
		}
		return("root");
	}

	tString tWidget::RestingFormat() {
		// A disabled widget keeps :disabled. :enabled is the resting rule when
		// one was written and no ancestor is asking for another style.
		if (!IsEnabled() && HasSpeudoClass("disabled")) {
			return("disabled");
		}
		if (m_Parent != nullptr) {
			tString wParent = m_Parent->ChildRestingFormat();
			if (wParent != "root") {
				return(wParent);
			}
		}
		if (IsEnabled() && HasSpeudoClass("enabled")) {
			return("enabled");
		}
		return("root");
	}

	void tWidget::RefreshRestingFormat() {
		tWidget* wFocus = Window()->Focus();
		tWidget* wHover = Window()->Hover();
		for (auto wChild : m_ChildrenVector) {
			if ((wChild != wFocus) && (wChild != wHover) && (wChild->HasSpeudoClass("focus") || wChild->HasSpeudoClass("hover"))) {
				wChild->ApplyFormat(wChild->RestingFormat());
			}
			wChild->RefreshRestingFormat();
		}
	}

	tBool tWidget::AddChildren(tWidget* sWidget) {
		for (auto wWidget : m_ChildrenVector) {
			if (wWidget->Id() == sWidget->Id()) return(false);
		}
		sWidget->m_Parent = this;
		sWidget->m_Order = m_ChildrenVector.size();
		m_ChildrenVector.push_back(sWidget);
		if (sWidget->Focusable()) m_FocusableVector.push_back(sWidget);
		return(true);
	}

	tBool tWidget::DeleteChildren(tWidget* sWidget) {
		if (m_ChildrenVector.empty()) return(false);
		tBool wOk = false;
		tIteratorWidget wIterator;
		for (wIterator = m_ChildrenVector.begin(); wIterator != m_ChildrenVector.end(); wIterator++) {
			if (*wIterator == sWidget) {
				m_ChildrenVector.erase(wIterator);
				wOk = true;
				break;
			}
		}
		if (wOk && sWidget->Focusable()) {
			for (wIterator = m_FocusableVector.begin(); wIterator != m_FocusableVector.end(); wIterator++) {
				if (*wIterator == sWidget) {
					m_FocusableVector.erase(wIterator);
					break;
				}
			}
		}
		// Renum order. The child is no longer in this parent.
		if (wOk) {
			sWidget->m_Parent = nullptr;
			tVectorWidget wChildren;
			RenumOrder(wChildren);
			tInt wOrder = 0;
			for (auto wWidget : wChildren) {
				wWidget->m_Order = wOrder++;
			}
		}

		return(wOk);
	}

	void tWidget::ReleaseTimers() {
		tWindow* wWindow = Window();
		if (wWindow != nullptr) {
			wWindow->DeleteTimer(this);
		}
		for (auto wChild : m_ChildrenVector) {
			wChild->ReleaseTimers();
		}
	}

	tInt tWidget::ChildrenCount() {
		return static_cast<tInt>(m_ChildrenVector.size());
	}

	tWidget* tWidget::ChildrenAt(tInt sIndex) {
		if ((sIndex < 0) || (sIndex >= static_cast<tInt>(m_ChildrenVector.size()))) {
			return nullptr;
		}
		return m_ChildrenVector[static_cast<size_t>(sIndex)];
	}

	tBool tWidget::PlaceChild(tWidget* sWidget, tInt sIndex) {
		if ((sWidget == nullptr) || (sWidget == this)) {
			return false;
		}
		// A widget cannot be placed inside itself.
		for (tWidget* wWalk = this; wWalk != nullptr; wWalk = wWalk->Parent()) {
			if (wWalk == sWidget) {
				return false;
			}
		}
		tWidget* wOld = sWidget->Parent();
		if (wOld != this) {
			for (auto wWidget : m_ChildrenVector) {
				if (wWidget->Id() == sWidget->Id()) {
					return false;
				}
			}
			if (wOld != nullptr) {
				wOld->DeleteChildren(sWidget);
			}
			sWidget->Visible(true);
		}
		tVectorWidget wRest;
		for (auto wChild : m_ChildrenVector) {
			if (wChild != sWidget) {
				wRest.push_back(wChild);
			}
		}
		// TopChildren moves the hit child to the end of the vector. m_Order is the
		// list the file and the layout use, so the slot is counted in that order.
		std::stable_sort(wRest.begin(), wRest.end(), [](const tWidget* sW1, const tWidget* sW2) {
			return sW1->m_Order < sW2->m_Order;
		});
		if (sIndex < 0) {
			sIndex = 0;
		}
		if (sIndex > static_cast<tInt>(wRest.size())) {
			sIndex = static_cast<tInt>(wRest.size());
		}
		wRest.insert(wRest.begin() + sIndex, sWidget);
		m_ChildrenVector = wRest;
		sWidget->m_Parent = this;
		if (sWidget->Focusable()) {
			tBool wListed = false;
			for (auto wFocus : m_FocusableVector) {
				if (wFocus == sWidget) {
					wListed = true;
					break;
				}
			}
			if (!wListed) {
				m_FocusableVector.push_back(sWidget);
			}
		}
		tInt wOrder = 0;
		for (auto wChild : m_ChildrenVector) {
			wChild->m_Order = wOrder++;
		}
		return true;
	}

	tBool tWidget::ChangeParent(tWidget* sParent) {
		if (m_Parent != nullptr) {
			m_Parent->DeleteChildren(this);
			this->Visible(false);
			m_Parent = nullptr;
		}
		if (sParent != nullptr) {
			sParent->AddChildren(this);
			this->Visible(true);
			return(true);
		}
		return(false);
	}

	void  tWidget::RenumOrder(tVectorWidget& sChildren) {
		sChildren = m_ChildrenVector;
		sort(sChildren.begin(), sChildren.end(),
			[](const tWidget* sW1, const tWidget* sW2) -> tBool
			{
				return sW1->m_Order < sW2->m_Order;
			});
	}


	void tWidget::SetMarginBorderAndPadding() {
		m_DelegateCss.Rect({ 0,0,m_Size.fX,m_Size.fY });
		m_DelegateCss.SetMarginBorderAndPadding(this);
		m_Padding = m_DelegateCss.PaddingRect();
		m_DelegatePos.Rect(m_Padding);
	}

	tFormatCss* tWidget::Format() {
		return(m_DelegateCss.Format());
	}

	void tWidget::TintBackground(tColor sColor) {
		m_DelegateCss.TintBackground(sColor);
		Invalidate();
	}

	void tWidget::MinWidth(tUnitCss sUnit) { m_MinWidth = sUnit; }
	tUnitCss tWidget::MinWidth() { return m_MinWidth; }
	void tWidget::MaxWidth(tUnitCss sUnit) { m_MaxWidth = sUnit; }
	tUnitCss tWidget::MaxWidth() { return m_MaxWidth; }
	void tWidget::MinHeight(tUnitCss sUnit) { m_MinHeight = sUnit; }
	tUnitCss tWidget::MinHeight() { return m_MinHeight; }
	void tWidget::MaxHeight(tUnitCss sUnit) { m_MaxHeight = sUnit; }
	tUnitCss tWidget::MaxHeight() { return m_MaxHeight; }

	SkScalar tWidget::ClampAxis(SkScalar sSize, SkScalar sParent, tBool sWidth) {
		auto wApply = [&](tUnitCss sUnit, tBool sMin) {
			if (sUnit.Empty()) {
				return;
			}
			SkScalar wLimit = (sUnit.Unit() == tUnitMetrics::percent) ? sUnit.SizePixels(sParent) : sUnit.Pixels() * Zoom();
			if (sMin) {
				if (sSize < wLimit) sSize = wLimit;
			} else if (sSize > wLimit) {
				sSize = wLimit;
			}
		};
		tFormatCss* wFormat = m_DelegateCss.Format();
		// Layout runs before the child ApplyFormat, so the delegate may still be empty.
		if (wFormat == nullptr && Window() != nullptr && Window()->FormatRoot() != nullptr) {
			tFormatRoot* wRoot = Window()->FormatRoot();
			if (m_Id != "") {
				wFormat = wRoot->Format("#" + StyleId());
			}
			if (wFormat == nullptr) {
				m_DelegateCss.InitFormat(wRoot, StyleClass(), StyleId(), "", ScreenScope());
				wFormat = m_DelegateCss.Format();
			}
		}
		// A limit written on the widget (XML attribute or property) wins over the CSS rule, like
		// width, height, left and top. The rule only gives the limits the widget leaves empty.
		tUnitCss wMin = sWidth ? m_MinWidth : m_MinHeight;
		if (wMin.Empty() && (wFormat != nullptr)) {
			wMin = sWidth ? wFormat->MinWidth() : wFormat->MinHeight();
		}
		wApply(wMin, true);
		tUnitCss wMax = sWidth ? m_MaxWidth : m_MaxHeight;
		if (wMax.Empty() && (wFormat != nullptr)) {
			wMax = sWidth ? wFormat->MaxWidth() : wFormat->MaxHeight();
		}
		wApply(wMax, false);
		if (sSize < 0) sSize = 0;
		return sSize;
	}


	void tWidget::AdoptWindowWidth() {
		if (Window() == nullptr) {
			return;
		}
		for (auto wChild : m_ChildrenVector) {
			// 0px means "stretch". A positive pixel width sizes the window.
			if (wChild->m_UnitWidth.Unit() == tUnitMetrics::pixels && wChild->m_UnitWidth.Value() > 0) {
				Window()->ContentSize(tInt(wChild->m_UnitWidth.Value()), 0);
				return;
			}
		}
	}

	void tWidget::IntrinsicText(SkScalar& sWidth, SkScalar& sHeight) {
		sWidth = 0;
		sHeight = 0;
	}

	void tWidget::ApplyFormat() {
#ifdef _DEBUG
		if (m_Id == k_IdDebug) {
			int a = 1;
		}
#endif	

		m_DelegateCss.InitFormat(Window()->FormatRoot(), StyleClass(), StyleId(), "", ScreenScope());
		// Layout from the base rule only. The XML attributes keep precedence.
		m_DelegatePos.ApplyLayoutCss(m_DelegateCss.RootFormat());
		if (m_Parent != nullptr) {
			m_DelegateCss.Inherit(m_Parent->Format());
		}
		// InitFormat lands on the base rule. A pressed, hovered or focused
		// widget keeps that pseudo across a resize; disabled still wins.
		tString wShown = m_DelegateCss.Key();
		tString wRest = RestingFormat();
		tString wKey = wRest;
		if (wRest != "disabled") {
			if ((wShown == "active") && HasSpeudoClass("active")) {
				wKey = "active";
			} else if ((wKey == "root") && ((wShown == "hover") || (wShown == "focus")) && HasSpeudoClass(wShown)) {
				wKey = wShown;
			}
		}
		m_DelegateCss.SetFormat(Window()->FormatRoot(), wKey);
		SetMarginBorderAndPadding();

		assert((m_Size.fX >= 0) && (m_Size.fY >= 0));

		LayoutChildren(m_Padding);
#ifdef _DEBUG
//		cout << "ApplyFormat :" << Id() << "-->" << Class() << " Rect " << m_Padding.fLeft << " : " << m_Padding.fTop << " : " << m_Padding.fRight << " : " << m_Padding.fBottom << endl;
#endif
	}

	void tWidget::ApplyFormatUp() {
		tWidget* wTop = this;
		// An auto axis is sized by the parent from the content, so the parent must lay out again.
		// none is an unset length (a client slot, a width that was never written). It is not auto:
		// climbing through it lays the whole window out, including the designer shell.
		while ((wTop->m_Parent != nullptr) && (wTop->m_UnitWidth.IsAuto() || wTop->m_UnitHeight.IsAuto())) {
			wTop = wTop->m_Parent;
		}
		wTop->ApplyFormat();
	}

	void tWidget::LayoutChildren(SkRect sRect) {
		m_DelegatePos.Rect(sRect);
		m_DelegatePos.SetChildrenPosAndRect(this);

		// Recursive for all childrens 
		for (auto wWidget : m_ChildrenVector) {
			wWidget->ApplyFormat();
		}
		// Children may have grown to fit a wrapped line. Stack the block again.
		m_DelegatePos.Reflow(this);
	}

	void  tWidget::ApplyFormat(tString sKey, tBool sInvalidate) {
#ifdef _DEBUG
		if (m_Id == k_IdDebug) {
			int a = 1;
		}
#endif	
		if (m_DelegateCss.SetFormat(Window()->FormatRoot(), sKey)) {
			// Prepare Format
			SetMarginBorderAndPadding();
			PropagateInherit();
		} else {
			if (m_DelegateCss.SetFormat(Window()->FormatRoot(), "root")) {
				// Prepare Format
				SetMarginBorderAndPadding();
				PropagateInherit();
			}
		}
		if (sInvalidate) InvalidateSelf();
	}

	void tWidget::PropagateInherit() {
		for (auto wChild : m_ChildrenVector) {
			wChild->m_DelegateCss.Inherit(Format());
			wChild->SetMarginBorderAndPadding();
			wChild->PropagateInherit();
			wChild->InvalidateSelf();
		}
	}

	tBool tWidget::HasSpeudoClass(tString sKey) {
		return(m_DelegateCss.HasSpeudoClass(sKey));
	}

	void tWidget::DropHoverFormat() {
		if (!HasSpeudoClass("hover")) {
			return;
		}
		// A focused widget keeps :focus. Without that rule, return to the base style.
		// Leaving :hover in place made the color stick after the pointer exited.
		if ((this == Window()->Focus()) && HasSpeudoClass("focus")) {
			ApplyFormat("focus");
		} else {
			ApplyFormat(RestingFormat());
		}
	}

	void tWidget::SetChildrenPos() {
		m_DelegatePos.SetChildrenPosAndRect(this);
		for (auto wWidget : m_ChildrenVector) {
			wWidget->SetChildrenPos();
		}
	}


	// Both conversions follow DelegatePaint and DelegateMouseEvent: a child is
	// offset by its position plus the scroll offset of its parent, unless fixed.
	void  tWidget::PointGlobalToChild(SkScalar sX, SkScalar sY, SkPoint& sPoint) {
		sPoint.set(sX, sY);
		for (tWidget* wWidget = this; wWidget != nullptr; wWidget = wWidget->m_Parent) {
			sPoint.fX -= wWidget->m_Position.fX;
			sPoint.fY -= wWidget->m_Position.fY;
			if ((wWidget->m_Parent != nullptr) && !wWidget->m_Fixed) {
				SkPoint wScrollPos = wWidget->m_Parent->ScrollPos();
				sPoint.fX -= wScrollPos.fX;
				sPoint.fY -= wScrollPos.fY;
			}
		}
	}

	void tWidget::PointChildToGlobal(SkScalar sX, SkScalar sY, SkPoint& sPoint) {
		sPoint.set(sX, sY);
		for (tWidget* wWidget = this; wWidget != nullptr; wWidget = wWidget->m_Parent) {
			sPoint.fX += wWidget->m_Position.fX;
			sPoint.fY += wWidget->m_Position.fY;
			if ((wWidget->m_Parent != nullptr) && !wWidget->m_Fixed) {
				SkPoint wScrollPos = wWidget->m_Parent->ScrollPos();
				sPoint.fX += wScrollPos.fX;
				sPoint.fY += wScrollPos.fY;
			}
		}
	}

	void tWidget::Invalidate() {
		// next loop on idle launch fWindow->inval();
		Window()->Invalidate();
	};

    void tWidget::InvalidateSelf() {
        // next loop on idle launch fWindow->inval();
        Window()->Invalidate(this);
    }

	void tWidget::InvalidateWidthChildren() {
		for (auto wChild : m_ChildrenVector) {
			wChild->InvalidateWidthChildren();
		}
		Invalidate();
	}


	void tWidget::Hide() { m_Visible = false; }
	void tWidget::Show() { m_Visible = true; }


	void tWidget::Display(tDisplay sDisplay) { m_DelegatePos.m_Display = sDisplay; };
	tDisplay tWidget::Display() { return(m_DelegatePos.m_Display); };

	tUnitCss tWidget::UnitFromText(const tChar* sText) {
		// Missing text is not a length. 0px is written only when the text says so.
		if (sText == nullptr || sText[0] == '\0') {
			return tUnitCss();
		}
		// A written auto is kept (Str() prints it back). Layout treats it like an unset length.
		if (tString(sText) == "auto") {
			return tUnitCss::Auto();
		}
		tChar* wEnd = nullptr;
		tFloat wValue = std::strtof(sText, &wEnd);
		tString wUnit = (wEnd != nullptr) ? tString(wEnd) : tString();
		tUnitMetrics wMetrics = tUnitMetrics::pixels;
		if (wUnit == "cm") {
			wMetrics = tUnitMetrics::centimeters;
		} else if (wUnit == "mm") {
			wMetrics = tUnitMetrics::millimeters;
		} else if (wUnit == "pt") {
			wMetrics = tUnitMetrics::points;
		} else if (wUnit == "in") {
			wMetrics = tUnitMetrics::inches;
		} else if (wUnit == "pc") {
			wMetrics = tUnitMetrics::picas;
		} else if (wUnit == "%") {
			wMetrics = tUnitMetrics::percent;
		} else if (wUnit == "em") {
			wMetrics = tUnitMetrics::em;
		}
		return tUnitCss(wValue, wMetrics);
	}

	namespace {

		tLayout LayoutFromText(const tChar* sText) {
			tString wLayout = (sText != nullptr) ? tString(sText) : tString();
			if (wLayout == "block") {
				return tLayout::Block;
			}
			if (wLayout == "inline") {
				return tLayout::Inline;
			}
			if (wLayout == "inline-block") {
				return tLayout::InlineBlock;
			}
			if (wLayout == "flex") {
				return tLayout::Flex;
			}
			if (wLayout == "grid") {
				return tLayout::Grid;
			}
			return tLayout::Edge;
		}

		tString Trimmed(const tString& sText) {
			tSize wBegin = sText.find_first_not_of(" \t\r\n");
			if (wBegin == tString::npos) return tString();
			tSize wEnd = sText.find_last_not_of(" \t\r\n");
			return sText.substr(wBegin, wEnd - wBegin + 1);
		}

		// One side of a grid line: "3", "-1" or "span 2". Returns false for anything else.
		tBool GridLinePart(const tString& sText, tInt& sLine, tInt& sSpan) {
			tString wText = Trimmed(sText);
			if (wText.empty()) return false;
			if (wText.compare(0, 4, "span") == 0) {
				sSpan = atoi(wText.c_str() + 4);
				return sSpan > 0;
			}
			sLine = atoi(wText.c_str());
			return sLine != 0;
		}

		tJustifyContent JustifyFromText(const tChar* sText) {
			tString wJustify = (sText != nullptr) ? tString(sText) : tString();
			if (wJustify == "flex-end") {
				return tJustifyContent::End;
			}
			if (wJustify == "center") {
				return tJustifyContent::Center;
			}
			if (wJustify == "space-between") {
				return tJustifyContent::SpaceBetween;
			}
			if (wJustify == "space-around") {
				return tJustifyContent::SpaceAround;
			}
			if (wJustify == "space-evenly") {
				return tJustifyContent::SpaceEvenly;
			}
			return tJustifyContent::Start;
		}

		tAlignItems AlignFromText(const tChar* sText) {
			tString wAlign = (sText != nullptr) ? tString(sText) : tString();
			if (wAlign == "flex-start" || wAlign == "start") {
				return tAlignItems::Start;
			}
			if (wAlign == "flex-end" || wAlign == "end") {
				return tAlignItems::End;
			}
			if (wAlign == "center") {
				return tAlignItems::Center;
			}
			return tAlignItems::Stretch;
		}

		tDisplay DisplayFromText(const tChar* sText) {
			tString wDisplay = (sText != nullptr) ? tString(sText) : tString("absolute");
			if (wDisplay == "top") {
				return tDisplay::Top;
			}
			if (wDisplay == "bottom") {
				return tDisplay::Bottom;
			}
			if (wDisplay == "left") {
				return tDisplay::Left;
			}
			if (wDisplay == "right") {
				return tDisplay::Right;
			}
			if (wDisplay == "client" || wDisplay == "block" || wDisplay == "inline" || wDisplay == "inline-block" || wDisplay == "flex" || wDisplay == "grid") {
				// block, inline and flex also fill the free area when the parent docks.
				return tDisplay::Client;
			}
			if (wDisplay == "center") {
				return tDisplay::Center;
			}
			if (wDisplay == "css") {
				return tDisplay::Css;
			}
			return tDisplay::Absolute;
		}

	}

	void tWidget::ReadXML(tXmlNode* sNode) {
		Id(sNode->AttributeString("id"));
		// Space-separated names are merged left to right. One name stays a single class.
		tString wClass = sNode->AttributeString("class");
		if (wClass != "") {
			SubClass(wClass);
		}
		if (sNode->Attribute("cursor") != nullptr) {
			MouseCursor(MouseCursorFromText(sNode->AttributeString("cursor")));
		}
		// A missing visible stays shown.
		if (sNode->Attribute("visible") != nullptr) {
			Visible(sNode->AttributeBool("visible", true));
		}
		// HTML boolean attribute: present means disabled, unless the value is false or 0.
		if (sNode->Attribute("disabled") != nullptr) {
			tString wText = sNode->AttributeString("disabled");
			tBool wExplicitlyOn = (wText == "false") || (wText == "0");
			Enabled(wExplicitlyOn);
		}
		// A missing display keeps the factory value. A tab control is client and a
		// splitter is left; forcing absolute here drops them out of the dock.
		if (sNode->Attribute("display") != nullptr) {
			Display(DisplayFromText(sNode->Attribute("display")));
		}
		// Absent insets stay empty so a stylesheet inset still applies. 0px is a real zero.
		const tChar* wLeftText = sNode->Attribute("left");
		const tChar* wTopText = sNode->Attribute("top");
		const tChar* wRightText = sNode->Attribute("right");
		const tChar* wBottomText = sNode->Attribute("bottom");
		UnitX((wLeftText == nullptr || wLeftText[0] == 0) ? tUnitCss() : UnitFromText(wLeftText));
		UnitY((wTopText == nullptr || wTopText[0] == 0) ? tUnitCss() : UnitFromText(wTopText));
		UnitRight((wRightText == nullptr || wRightText[0] == 0) ? tUnitCss() : UnitFromText(wRightText));
		UnitBottom((wBottomText == nullptr || wBottomText[0] == 0) ? tUnitCss() : UnitFromText(wBottomText));
		// A missing width or height is auto. 0px stays a real zero.
		const tChar* wWidthText = sNode->Attribute("width");
		const tChar* wHeightText = sNode->Attribute("height");
		tUnitCss wWidth = (wWidthText == nullptr || wWidthText[0] == 0) ? tUnitCss() : UnitFromText(wWidthText);
		tUnitCss wHeight = (wHeightText == nullptr || wHeightText[0] == 0) ? tUnitCss() : UnitFromText(wHeightText);
		UnitWidth(wWidth);
		UnitHeight(wHeight);

		// Absent attributes stay unset. 0px would be a real bound.
		if (sNode->Attribute("min-width") != nullptr) {
			MinWidth(UnitFromText(sNode->Attribute("min-width")));
		}
		if (sNode->Attribute("max-width") != nullptr) {
			MaxWidth(UnitFromText(sNode->Attribute("max-width")));
		}
		if (sNode->Attribute("min-height") != nullptr) {
			MinHeight(UnitFromText(sNode->Attribute("min-height")));
		}
		if (sNode->Attribute("max-height") != nullptr) {
			MaxHeight(UnitFromText(sNode->Attribute("max-height")));
		}
		// display="flex" both fills the parent and lays the children out as flex.
		// layout="flex" sets the children layout alone, so a docked band
		// (display="bottom") can still be a flex row.
		tLayout wLayout = LayoutFromText(sNode->Attribute("display"));
		if (sNode->Attribute("layout") != nullptr) {
			wLayout = LayoutFromText(sNode->Attribute("layout"));
		}
		if (wLayout != tLayout::Edge) {
			Layout(wLayout);
		}
		const tChar* wDirection = sNode->Attribute("flex-direction");
		if (wDirection != nullptr && tString(wDirection) == "column") {
			FlexDirection(tFlexDirection::Column);
		}
		// "wrap" is the CSS word. The designer property is a bool, so a saved file
		// says "true". Both turn wrapping on. "nowrap" and "false" turn it off.
		const tChar* wWrap = sNode->Attribute("flex-wrap");
		if (wWrap != nullptr) {
			tString wValue(wWrap);
			if ((wValue == "wrap") || (wValue == "true") || (wValue == "1")) {
				FlexWrap(true);
			} else if ((wValue == "nowrap") || (wValue == "false") || (wValue == "0")) {
				FlexWrap(false);
			}
		}
		if (sNode->Attribute("justify-content") != nullptr) {
			JustifyContent(JustifyFromText(sNode->Attribute("justify-content")));
		}
		if (sNode->Attribute("align-items") != nullptr) {
			AlignItems(AlignFromText(sNode->Attribute("align-items")));
		}
		if (sNode->Attribute("gap") != nullptr) {
			Gap(UnitFromText(sNode->Attribute("gap")));
		}
		if (sNode->Attribute("row-gap") != nullptr) {
			RowGap(UnitFromText(sNode->Attribute("row-gap")));
		}
		if (sNode->Attribute("column-gap") != nullptr) {
			ColumnGap(UnitFromText(sNode->Attribute("column-gap")));
		}
		// Grid container.
		if (sNode->Attribute("grid-template-columns") != nullptr) {
			GridTemplateColumns(GridTracksFromText(sNode->Attribute("grid-template-columns")));
		}
		if (sNode->Attribute("grid-template-rows") != nullptr) {
			GridTemplateRows(GridTracksFromText(sNode->Attribute("grid-template-rows")));
		}
		if (sNode->Attribute("justify-items") != nullptr) {
			JustifyItems(AlignFromText(sNode->Attribute("justify-items")));
		}
		if (sNode->Attribute("align-content") != nullptr) {
			AlignContent(AlignFromText(sNode->Attribute("align-content")));
		}
		// Grid item.
		if (sNode->Attribute("grid-column") != nullptr) {
			tInt wStart = 0;
			tInt wSpan = 1;
			tInt wEnd = 0;
			GridPlacementFromText(sNode->Attribute("grid-column"), wStart, wSpan, wEnd);
			GridColumn(wStart, wSpan, wEnd);
		}
		if (sNode->Attribute("grid-row") != nullptr) {
			tInt wStart = 0;
			tInt wSpan = 1;
			tInt wEnd = 0;
			GridPlacementFromText(sNode->Attribute("grid-row"), wStart, wSpan, wEnd);
			GridRow(wStart, wSpan, wEnd);
		}

		ReadSvg(sNode);

		if (XmlChildrenConsumed()) {
			return;
		}
		for (tXmlNode* wChild = sNode->FirstChild(); wChild != nullptr; wChild = wChild->Next()) {
			tWidget* wMade = tWidgetFactory::ReadWidget(wChild);
			if (wMade != nullptr) {
				AddChildren(wMade);
			}
		}
	}

	tBool tWidget::XmlChildrenConsumed() { return false; }
	void tWidget::Layout(tLayout sLayout) { m_DelegatePos.Layout(sLayout); }
	void tWidget::FlexDirection(tFlexDirection sDirection) { m_DelegatePos.FlexDirection(sDirection); }
	void tWidget::FlexWrap(tBool sWrap) { m_DelegatePos.FlexWrap(sWrap); }
	void tWidget::JustifyContent(tJustifyContent sJustify) { m_DelegatePos.JustifyContent(sJustify); }
	void tWidget::AlignItems(tAlignItems sAlign) { m_DelegatePos.AlignItems(sAlign); }
	void tWidget::Gap(tUnitCss sGap) { m_DelegatePos.Gap(sGap); }
	void tWidget::RowGap(tUnitCss sGap) { m_DelegatePos.RowGap(sGap); }
	void tWidget::ColumnGap(tUnitCss sGap) { m_DelegatePos.ColumnGap(sGap); }
	void tWidget::GridTemplateColumns(const tGridTracks& sTracks) { m_DelegatePos.GridTemplateColumns(sTracks); }
	void tWidget::GridTemplateRows(const tGridTracks& sTracks) { m_DelegatePos.GridTemplateRows(sTracks); }
	void tWidget::JustifyItems(tAlignItems sAlign) { m_DelegatePos.JustifyItems(sAlign); }
	void tWidget::AlignContent(tAlignItems sAlign) { m_DelegatePos.AlignContent(sAlign); }
	void tWidget::GridColumn(tInt sStart, tInt sSpan, tInt sEnd) { m_DelegatePos.GridColumn(sStart, sSpan, sEnd); }
	void tWidget::GridRow(tInt sStart, tInt sSpan, tInt sEnd) { m_DelegatePos.GridRow(sStart, sSpan, sEnd); }

	namespace {

		const tChar* k_ChoicesBool = "true|false";
		const tChar* k_ChoicesDisplay = "top|bottom|left|right|client|absolute|center|css";
		const tChar* k_ChoicesLayout = "edge|block|inline|inline-block|flex|grid";
		const tChar* k_ChoicesCursor = "default|arrow|pointer|text|wait|crosshair|move|ew-resize|ns-resize|nesw-resize|nwse-resize|not-allowed|none";
		const tChar* k_ChoicesDirection = "row|column";
		const tChar* k_ChoicesJustify = "flex-start|flex-end|center|space-between|space-around|space-evenly";
		const tChar* k_ChoicesAlign = "stretch|flex-start|flex-end|center";

		tString BoolText(tBool sValue) { return sValue ? "true" : "false"; }

		tBool BoolValue(const tString& sValue) { return (sValue == "true") || (sValue == "1"); }

		tString LengthText(tUnitCss sUnit) {
			// Unit none prints nothing. A written auto prints "auto". A written 0px still prints "0px".
			return sUnit.Str();
		}

		tUnitCss LengthValue(const tString& sValue) {
			if (sValue == "") {
				return tUnitCss();
			}
			if (sValue == "auto") {
				return tUnitCss::Auto();
			}
			return tWidget::UnitFromText(sValue.c_str());
		}

		tString DisplayText(tDisplay sDisplay) {
			switch (sDisplay) {
			case tDisplay::Top: return "top";
			case tDisplay::Bottom: return "bottom";
			case tDisplay::Left: return "left";
			case tDisplay::Right: return "right";
			case tDisplay::Client: return "client";
			case tDisplay::Absolute: return "absolute";
			case tDisplay::Center: return "center";
			case tDisplay::Css: return "css";
			default: return "";
			}
		}

		tString LayoutText(tLayout sLayout) {
			switch (sLayout) {
			case tLayout::Block: return "block";
			case tLayout::Inline: return "inline";
			case tLayout::InlineBlock: return "inline-block";
			case tLayout::Flex: return "flex";
			case tLayout::Grid: return "grid";
			default: return "edge";
			}
		}

		tString JustifyText(tJustifyContent sJustify) {
			switch (sJustify) {
			case tJustifyContent::End: return "flex-end";
			case tJustifyContent::Center: return "center";
			case tJustifyContent::SpaceBetween: return "space-between";
			case tJustifyContent::SpaceAround: return "space-around";
			case tJustifyContent::SpaceEvenly: return "space-evenly";
			default: return "flex-start";
			}
		}

		tString AlignText(tAlignItems sAlign) {
			switch (sAlign) {
			case tAlignItems::Start: return "flex-start";
			case tAlignItems::End: return "flex-end";
			case tAlignItems::Center: return "center";
			default: return "stretch";
			}
		}

		tString TrackWord(const tGridTrack& sTrack) {
			if (sTrack.m_Kind == tGridTrack::tKind::Fr) {
				tStringStream wStream;
				wStream << sTrack.m_Fr << "fr";
				return wStream.str();
			}
			if (sTrack.m_Kind == tGridTrack::tKind::Fixed) {
				return LengthText(sTrack.m_Size);
			}
			if (sTrack.m_Kind == tGridTrack::tKind::MinMax) {
				tString wMin = sTrack.m_MinAuto ? tString("auto") : LengthText(sTrack.m_Size);
				tString wMax = "auto";
				if (sTrack.m_MaxKind == tGridTrack::tKind::Fr) {
					tStringStream wStream;
					wStream << sTrack.m_Fr << "fr";
					wMax = wStream.str();
				} else if (sTrack.m_MaxKind == tGridTrack::tKind::Fixed) {
					wMax = LengthText(sTrack.m_MaxSize);
				}
				return "minmax(" + wMin + ", " + wMax + ")";
			}
			return "auto";
		}

		tString TracksText(const tGridTracks& sTracks) {
			tString wOut;
			for (const tGridTrack& wTrack : sTracks) {
				if (wOut != "") {
					wOut += " ";
				}
				wOut += TrackWord(wTrack);
			}
			return wOut;
		}

		tString PlacementText(tInt sStart, tInt sSpan, tInt sEnd) {
			if (sEnd < 0) {
				if (sStart > 0) {
					return std::to_string(sStart) + " / " + std::to_string(sEnd);
				}
				return std::to_string(sEnd);
			}
			if ((sStart <= 0) && (sSpan <= 1)) {
				return "";
			}
			if (sStart <= 0) {
				return "span " + std::to_string(sSpan);
			}
			if (sSpan <= 1) {
				return std::to_string(sStart);
			}
			return std::to_string(sStart) + " / span " + std::to_string(sSpan);
		}

	}

	void tWidget::Properties(vector<tPropertyDesc>& sList) {
		AddProperty(sList, "id", "Identity", tPropertyKind::Text);
		AddProperty(sList, "class", "Identity", tPropertyKind::Text);
		AddProperty(sList, "cursor", "Identity", tPropertyKind::Enum, k_ChoicesCursor);
		AddProperty(sList, "visible", "Identity", tPropertyKind::Bool, k_ChoicesBool);
		AddProperty(sList, "disabled", "Identity", tPropertyKind::Bool, k_ChoicesBool);
		AddProperty(sList, "display", "Box", tPropertyKind::Enum, k_ChoicesDisplay);
		AddProperty(sList, "left", "Box", tPropertyKind::Length);
		AddProperty(sList, "top", "Box", tPropertyKind::Length);
		AddProperty(sList, "right", "Box", tPropertyKind::Length);
		AddProperty(sList, "bottom", "Box", tPropertyKind::Length);
		AddProperty(sList, "width", "Box", tPropertyKind::Length);
		AddProperty(sList, "height", "Box", tPropertyKind::Length);
		AddProperty(sList, "min-width", "Box", tPropertyKind::Length);
		AddProperty(sList, "max-width", "Box", tPropertyKind::Length);
		AddProperty(sList, "min-height", "Box", tPropertyKind::Length);
		AddProperty(sList, "max-height", "Box", tPropertyKind::Length);
		AddProperty(sList, "layout", "Layout", tPropertyKind::Enum, k_ChoicesLayout);
		AddProperty(sList, "flex-direction", "Layout", tPropertyKind::Enum, k_ChoicesDirection);
		AddProperty(sList, "flex-wrap", "Layout", tPropertyKind::Bool, k_ChoicesBool);
		AddProperty(sList, "justify-content", "Layout", tPropertyKind::Enum, k_ChoicesJustify);
		AddProperty(sList, "align-items", "Layout", tPropertyKind::Enum, k_ChoicesAlign);
		AddProperty(sList, "gap", "Layout", tPropertyKind::Length);
		AddProperty(sList, "row-gap", "Layout", tPropertyKind::Length);
		AddProperty(sList, "column-gap", "Layout", tPropertyKind::Length);
		AddProperty(sList, "grid-template-columns", "Grid", tPropertyKind::Text);
		AddProperty(sList, "grid-template-rows", "Grid", tPropertyKind::Text);
		AddProperty(sList, "justify-items", "Grid", tPropertyKind::Enum, k_ChoicesAlign);
		AddProperty(sList, "align-content", "Grid", tPropertyKind::Enum, k_ChoicesAlign);
		AddProperty(sList, "grid-column", "Grid", tPropertyKind::Text);
		AddProperty(sList, "grid-row", "Grid", tPropertyKind::Text);
	}

	tBool tWidget::PropertyText(const tChar* sName, tString& sValue) {
		tString wName = (sName != nullptr) ? tString(sName) : tString();
		if (wName == "id") { sValue = Id(); return true; }
		if (wName == "class") { sValue = Class(); return true; }
		if (wName == "cursor") { sValue = MouseCursorText(m_MouseCursor); return true; }
		// The written flag, not the effective one: display:none must not turn into visible=false.
		if (wName == "visible") { sValue = BoolText(m_Visible); return true; }
		if (wName == "disabled") { sValue = BoolText(!Enabled()); return true; }
		if (wName == "display") { sValue = DisplayText(Display()); return true; }
		if (wName == "left") { sValue = LengthText(m_UnitX); return true; }
		if (wName == "top") { sValue = LengthText(m_UnitY); return true; }
		if (wName == "right") { sValue = LengthText(m_UnitRight); return true; }
		if (wName == "bottom") { sValue = LengthText(m_UnitBottom); return true; }
		if (wName == "width") { sValue = LengthText(m_UnitWidth); return true; }
		if (wName == "height") { sValue = LengthText(m_UnitHeight); return true; }
		if (wName == "min-width") { sValue = LengthText(m_MinWidth); return true; }
		if (wName == "max-width") { sValue = LengthText(m_MaxWidth); return true; }
		if (wName == "min-height") { sValue = LengthText(m_MinHeight); return true; }
		if (wName == "max-height") { sValue = LengthText(m_MaxHeight); return true; }
		if (wName == "layout") { sValue = LayoutText(m_DelegatePos.m_Layout); return true; }
		if (wName == "flex-direction") { sValue = (m_DelegatePos.m_FlexDirection == tFlexDirection::Column) ? "column" : "row"; return true; }
		if (wName == "flex-wrap") { sValue = BoolText(m_DelegatePos.m_FlexWrap); return true; }
		if (wName == "justify-content") { sValue = JustifyText(m_DelegatePos.m_JustifyContent); return true; }
		if (wName == "align-items") { sValue = AlignText(m_DelegatePos.m_AlignItems); return true; }
		if (wName == "gap") {
			sValue = (m_DelegatePos.m_RowGap == m_DelegatePos.m_ColumnGap) ? LengthText(m_DelegatePos.m_RowGap) : tString();
			return true;
		}
		if (wName == "row-gap") { sValue = LengthText(m_DelegatePos.m_RowGap); return true; }
		if (wName == "column-gap") { sValue = LengthText(m_DelegatePos.m_ColumnGap); return true; }
		if (wName == "grid-template-columns") { sValue = TracksText(m_DelegatePos.m_GridColumns); return true; }
		if (wName == "grid-template-rows") { sValue = TracksText(m_DelegatePos.m_GridRows); return true; }
		if (wName == "justify-items") { sValue = AlignText(m_DelegatePos.m_JustifyItems); return true; }
		if (wName == "align-content") { sValue = AlignText(m_DelegatePos.m_AlignContent); return true; }
		if (wName == "grid-column") { sValue = PlacementText(m_DelegatePos.m_GridColumn, m_DelegatePos.m_GridColumnSpan, m_DelegatePos.m_GridColumnEnd); return true; }
		if (wName == "grid-row") { sValue = PlacementText(m_DelegatePos.m_GridRow, m_DelegatePos.m_GridRowSpan, m_DelegatePos.m_GridRowEnd); return true; }
		return false;
	}

	tBool tWidget::SetPropertyText(const tChar* sName, const tString& sValue) {
		tString wName = (sName != nullptr) ? tString(sName) : tString();
		if (wName == "id") {
			if (sValue != "") {
				Id(sValue);
			}
			return true;
		}
		if (wName == "class") {
			SubClass(sValue);
			ApplyFormat();
			return true;
		}
		if (wName == "cursor") { MouseCursor(MouseCursorFromText(sValue)); Invalidate(); return true; }
		if (wName == "visible") { Visible(BoolValue(sValue)); return true; }
		if (wName == "disabled") { Enabled(!BoolValue(sValue)); return true; }
		if (wName == "display") { Display(DisplayFromText(sValue.c_str())); return true; }
		if (wName == "left") { UnitX(LengthValue(sValue)); return true; }
		if (wName == "top") { UnitY(LengthValue(sValue)); return true; }
		if (wName == "right") { UnitRight(LengthValue(sValue)); return true; }
		if (wName == "bottom") { UnitBottom(LengthValue(sValue)); return true; }
		if (wName == "width") { UnitWidth(LengthValue(sValue)); return true; }
		if (wName == "height") { UnitHeight(LengthValue(sValue)); return true; }
		if (wName == "min-width") { MinWidth(LengthValue(sValue)); return true; }
		if (wName == "max-width") { MaxWidth(LengthValue(sValue)); return true; }
		if (wName == "min-height") { MinHeight(LengthValue(sValue)); return true; }
		if (wName == "max-height") { MaxHeight(LengthValue(sValue)); return true; }
		if (wName == "layout") { Layout(LayoutFromText(sValue.c_str())); return true; }
		if (wName == "flex-direction") { FlexDirection((sValue == "column") ? tFlexDirection::Column : tFlexDirection::Row); return true; }
		if (wName == "flex-wrap") { FlexWrap(BoolValue(sValue)); return true; }
		if (wName == "justify-content") { JustifyContent(JustifyFromText(sValue.c_str())); return true; }
		if (wName == "align-items") { AlignItems(AlignFromText(sValue.c_str())); return true; }
		if (wName == "gap") { Gap(LengthValue(sValue)); return true; }
		if (wName == "row-gap") { RowGap(LengthValue(sValue)); return true; }
		if (wName == "column-gap") { ColumnGap(LengthValue(sValue)); return true; }
		if (wName == "grid-template-columns") { GridTemplateColumns(GridTracksFromText(sValue.c_str())); return true; }
		if (wName == "grid-template-rows") { GridTemplateRows(GridTracksFromText(sValue.c_str())); return true; }
		if (wName == "justify-items") { JustifyItems(AlignFromText(sValue.c_str())); return true; }
		if (wName == "align-content") { AlignContent(AlignFromText(sValue.c_str())); return true; }
		if (wName == "grid-column") {
			tInt wStart = 0;
			tInt wSpan = 1;
			tInt wEnd = 0;
			GridPlacementFromText(sValue.c_str(), wStart, wSpan, wEnd);
			GridColumn(wStart, wSpan, wEnd);
			return true;
		}
		if (wName == "grid-row") {
			tInt wStart = 0;
			tInt wSpan = 1;
			tInt wEnd = 0;
			GridPlacementFromText(sValue.c_str(), wStart, wSpan, wEnd);
			GridRow(wStart, wSpan, wEnd);
			return true;
		}
		return false;
	}

	namespace {
		// A single word of a track list: "120px", "1fr" or "auto".
		tGridTrack GridTrackFromWord(const tString& sWord) {
			tGridTrack wTrack = { tGridTrack::tKind::Auto, tUnitCss(), 0, false, tGridTrack::tKind::Auto, tUnitCss() };
			if (sWord.size() > 2 && sWord.compare(sWord.size() - 2, 2, "fr") == 0) {
				wTrack.m_Kind = tGridTrack::tKind::Fr;
				wTrack.m_Fr = SkScalar(atof(sWord.c_str()));
				if (wTrack.m_Fr <= 0) wTrack.m_Fr = 1;
			} else if (sWord != "auto") {
				wTrack.m_Kind = tGridTrack::tKind::Fixed;
				wTrack.m_Size = tWidget::UnitFromText(sWord.c_str());
			}
			return wTrack;
		}

		// Index of the parenthesis closing the one at sOpen - 1, or the end of the text.
		tSize ClosingParenthesis(const tString& sText, tSize sOpen) {
			tInt wDepth = 1;
			tSize wClose = sOpen;
			while (wClose < sText.size() && wDepth > 0) {
				if (sText[wClose] == '(') wDepth++;
				else if (sText[wClose] == ')') wDepth--;
				if (wDepth > 0) wClose++;
			}
			return wClose;
		}
	}

	tGridTracks tWidget::GridTracksFromText(const tChar* sText) {
		tGridTracks wTracks;
		if (sText == nullptr) return wTracks;
		tString wText(sText);
		tSize wPos = 0;
		while (wPos < wText.size()) {
			// Skip separators.
			if (wText[wPos] == ' ' || wText[wPos] == '\t' || wText[wPos] == ',') {
				wPos++;
				continue;
			}
			// repeat(count, tracks): the inner list, count times.
			if (wText.compare(wPos, 7, "repeat(") == 0) {
				tSize wOpen = wPos + 7;
				tSize wClose = ClosingParenthesis(wText, wOpen);
				tString wInside = wText.substr(wOpen, wClose - wOpen);
				tSize wComma = wInside.find(',');
				tInt wCount = (wComma == tString::npos) ? 0 : atoi(wInside.c_str());
				if (wCount > 0) {
					tGridTracks wInner = GridTracksFromText(wInside.substr(wComma + 1).c_str());
					for (tInt wIndex = 0; wIndex < wCount; wIndex++) {
						wTracks.insert(wTracks.end(), wInner.begin(), wInner.end());
					}
				}
				wPos = (wClose < wText.size()) ? wClose + 1 : wText.size();
				continue;
			}
			// minmax(min, max): min is a length or auto, max a length, fr or auto.
			if (wText.compare(wPos, 7, "minmax(") == 0) {
				tSize wOpen = wPos + 7;
				tSize wClose = ClosingParenthesis(wText, wOpen);
				tString wInside = wText.substr(wOpen, wClose - wOpen);
				tSize wComma = wInside.find(',');
				tGridTrack wMin = GridTrackFromWord(Trimmed(wInside.substr(0, wComma)));
				tGridTrack wMax = GridTrackFromWord((wComma == tString::npos) ? tString("auto") : Trimmed(wInside.substr(wComma + 1)));
				tGridTrack wTrack = { tGridTrack::tKind::MinMax, wMin.m_Size, wMax.m_Fr, wMin.m_Kind != tGridTrack::tKind::Fixed, wMax.m_Kind, wMax.m_Size };
				wTracks.push_back(wTrack);
				wPos = (wClose < wText.size()) ? wClose + 1 : wText.size();
				continue;
			}
			tSize wEnd = wText.find_first_of(" \t,", wPos);
			if (wEnd == tString::npos) wEnd = wText.size();
			tString wToken = wText.substr(wPos, wEnd - wPos);
			wPos = wEnd;
			wTracks.push_back(GridTrackFromWord(wToken));
		}
		return wTracks;
	}

	void tWidget::GridPlacementFromText(const tChar* sText, tInt& sStart, tInt& sSpan, tInt& sEnd) {
		sStart = 0;
		sSpan = 1;
		sEnd = 0;
		if (sText == nullptr) return;
		tString wText(sText);
		tSize wSlash = wText.find('/');
		tString wFirst = (wSlash == tString::npos) ? wText : wText.substr(0, wSlash);
		tString wSecond = (wSlash == tString::npos) ? tString() : wText.substr(wSlash + 1);
		tInt wStartLine = 0;
		tInt wStartSpan = 0;
		tInt wEndLine = 0;
		tInt wEndSpan = 0;
		GridLinePart(wFirst, wStartLine, wStartSpan);
		GridLinePart(wSecond, wEndLine, wEndSpan);
		if (wStartLine > 0) {
			sStart = wStartLine;
			if (wEndLine > sStart) sSpan = wEndLine - sStart;
			else if (wEndLine < 0) sEnd = wEndLine;
			else if (wEndSpan > 0) sSpan = wEndSpan;
		} else if (wStartSpan > 0) {
			sSpan = wStartSpan;
			// "span 2 / 5": ends on line 5.
			if (wEndLine > sSpan) sStart = wEndLine - sSpan;
		}
	}

	// Interface UI ============================================================
	tBool tWidget::onChar(SkUnichar sChar, skui::ModifierKey sModifierKey) { return(false); }
	tBool tWidget::onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) { return(false); }

	tBool tWidget::onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey) {
		m_Click.fX = sX;
		m_Click.fY = sY;
		if (m_Parent != nullptr) {
			m_Parent->TopChildren(this);
		}
		if (m_Focusable) {
			Window()->Focus(this);
		}

		// :active is the pressed look and wins while the button is down, even
		// when the widget is focused. Without an :active rule, ApplyFormat
		// would fall back to the base style and wipe :focus, so keep it.
		if (HasSpeudoClass("active") || !((this == Window()->Focus()) && HasSpeudoClass("focus"))) {
			ApplyFormat("active");
		}

		if (m_Movable) {
			Window()->Capture(this);
			m_Moved = true;
		}
		m_LastPos.fX = sX;
		m_LastPos.fY = sY;

		InvalidateSelf();
		return(true);
	}

	tBool tWidget::onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey) {
		// Release Capture
		Window()->Capture(nullptr);

		m_Moved = false;
		// Capture delivers mouse-up even when the pointer has already left.
		tBool wInside = m_DelegateCss.PointInMargin(SkPoint{ sX, sY });
		tBool wFocusHoldsStyle = (this == Window()->Focus()) && HasSpeudoClass("focus");
		if (wInside && HasSpeudoClass("hover") && !wFocusHoldsStyle) {
			Window()->Hover(this);
			ApplyFormat("hover");
		} else if (wFocusHoldsStyle) {
			ApplyFormat("focus");
			Window()->Focus(this);
		} else {
			ApplyFormat(RestingFormat());
		}

		InvalidateSelf();
		return(true);
	}

	tBool tWidget::onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey) {
		if (Window()->Capture() == this) {
			m_Click.fX = sX;
			m_Click.fY = sY;
			if (m_Parent != nullptr) {
				if (m_Moved) {
					SkPoint wDiff{ sX - m_LastPos.fX, sY - m_LastPos.fY };
					SkPoint wPosition = m_Position;
					wPosition.fX += wDiff.fX;
					wPosition.fY += wDiff.fY;

					m_Position = wPosition;
					if (Window()->Capture() != nullptr)   Window()->Invalidate();
				}
			}
		}
		return(true);
	}

	tBool tWidget::onMouseWheel(SkScalar sDelta, skui::ModifierKey) { return(false); }
	tBool tWidget::onMouseScroll(SkScalar, SkScalar, tBool, tScrollPhase, skui::ModifierKey) { return(false); }
	tBool tWidget::onTouch(intptr_t owner, skui::InputState, float x, float y) { return(false); }

	// Platform-detected gesture events
	tBool tWidget::onFling(skui::InputState sState) { return(false); }
	tBool tWidget::onPinch(skui::InputState sState, SkScalar  sScale, SkScalar  ssX, SkScalar  sY) { return(false); }
	tBool tWidget::onUIStateChanged(const SkString& sStateName, const SkString& sStateValue) { return(false); }
	void tWidget::onPrePaint(SkCanvas* sCanvas) {  }

	void tWidget::onPaint(SkCanvas* sCanvas) {
		// For Debug 
#ifdef _DEBUG
		if (m_Id == k_IdDebug) {
			int a = 1;
		}
#endif
#ifdef __EMSCRIPTEN__DEBUG
		cout << m_Id << " ->on:paint()" << endl;
#endif
		m_DelegateCss.DrawBorder(sCanvas);
        // Visitor ===============================================
        if (m_Visitor != nullptr) {
            m_Visitor->onPaint(this, sCanvas);
        }
        return;
		//DrawDebug(sCanvas);
	}

	tBool tWidget::onResize(SkScalar sWidth, SkScalar sHeight) {
		if ((m_Size.fX == sWidth) && (m_Size.fY == sHeight)) {
			return(false);
		}

		m_Size.fX = sWidth;
		m_Size.fY = sHeight;

		assert((m_Size.fX >= 0) && (m_Size.fY >= 0));

		m_DelegateCss.Rect(SkRect{ 0,0,sWidth,sHeight });
		if (m_Id=="Root") ApplyFormat();
		// If Client Invalidate 
		for (auto wChild : m_ChildrenVector) {
			if (wChild->Display()==tDisplay::Client) wChild->InvalidateWidthChildren();
		}

		InvalidateSelf();

		return(true);
	}

	void tWidget::onTimer() {}

	void tWidget::onGetFocus() {}
	void tWidget::onLoseFocus() {}

	void tWidget::onScrollVertical(tWidget* sSender, SkScalar& sPosition) {}
	void tWidget::onScrollHorizontal(tWidget* sSender, SkScalar& sPosition) {}

	void tWidget::onSetValue(tWidget* sSender, SkScalar& sPosition) {}

	void tWidget::onInertia(SkScalar sX, SkScalar sY) {}
		
	tBool tWidget::DelegatePaint(SkCanvas* sCanvas) {

        if (Width() && Height() && Visible()) {
            // If applicable get Scroll;
			SkPoint wScrollPos{ 0,0 };
			// Rect of Widget
			SkRect   wRect;
			if ((m_Parent != nullptr) && !m_Fixed) {
				wScrollPos = m_Parent->ScrollPos();
			}
			SkScalar wX = m_Position.fX + wScrollPos.fX;
			SkScalar wY = m_Position.fY + wScrollPos.fY;

			// Make Current Rect (Parent reference) 
			wRect.setLTRB(wX, wY, wX + m_Size.fX, wY + m_Size.fY);

			// Outer box-shadow is painted outside the widget. Grow the clip by that margin
			// so the parent still clips it, but the widget rect does not.
			SkRect wShadowPad = m_DelegateCss.ShadowOutset();
			SkRect wPaintRect = wRect;
			wPaintRect.fLeft -= wShadowPad.fLeft;
			wPaintRect.fTop -= wShadowPad.fTop;
			wPaintRect.fRight += wShadowPad.fRight;
			wPaintRect.fBottom += wShadowPad.fBottom;

			// Intersect =======================================================
            if (sCanvas->quickReject(wPaintRect)) {
                return(false);
            }
            
            // Restore Canvas at the end =======================================
            SkAutoCanvasRestore  as(sCanvas, true);
            // Clip rect 
            sCanvas->clipRect(wPaintRect);
            // Translate left and top  of widget
            sCanvas->translate(wX, wY);
            
            SkPaint wPaint;
            wPaint.setDither(true);
            wPaint.setAntiAlias(true);
             
            // DrawBorder leaves a clip on the content box. Keep it for this widget's
            // text, then drop it so a child's outer shadow can cross into the padding.
            sCanvas->save();
            this->onPaint(sCanvas);
            sCanvas->restore();

			// Children stay inside the parent, but an outer shadow may cross that edge.
            // StackChildren paints z-index above the document order, scroll bars last.
            SkRRect* wInner = m_DelegateCss.Inner();
            tVectorWidget wOrdered;
            StackChildren(wOrdered);
			for (auto wChild : wOrdered) {
                sCanvas->save();
                SkRect wPad = wChild->m_DelegateCss.ShadowOutset();
                if (wPad.isEmpty()) {
                    sCanvas->clipRRect(*wInner);
                } else {
                    SkRect wClip = wInner->getBounds();
                    wClip.fLeft -= wPad.fLeft;
                    wClip.fTop -= wPad.fTop;
                    wClip.fRight += wPad.fRight;
                    wClip.fBottom += wPad.fBottom;
                    sCanvas->clipRect(wClip);
                }
				wChild->DelegatePaint(sCanvas);
                sCanvas->restore();
			}
			if (m_Parent == nullptr) {
				PaintFixed(sCanvas, this);
			}
            
			return(true);
		}
		return(false);
	}

	tBool  tWidget::MouseEvent(SkScalar sX, SkScalar sY, skui::InputState sState, skui::ModifierKey sModifierKey) {
		switch (sState) {
		case  skui::InputState::kDown: {
			// Managment Focus
			return(onMouseDown(sX, sY, sModifierKey));
			break;
		}
		case  skui::InputState::kMove: {
			return(onMouseMove(sX, sY, sModifierKey));
			break;
		}
		case  skui::InputState::kUp: {
			return(onMouseUp(sX, sY, sModifierKey));
			break;
		}
        case skui::InputState::kRight:  // only valid for fling
        case skui::InputState::kLeft : break; // only valid for fling
		}
		return(true);
	}

	void tWidget::StackChildren(tVectorWidget& sOrder) {
		struct tLayer {
			tWidget* m_Widget;
			tInt m_Band;
			tInt m_Z;
			tSize m_Order;
		};
		std::vector<tLayer> wLayers;
		for (auto wChild : m_ChildrenVector) {
			if (wChild->m_DelegatePos.m_PositionCss == tPositionCss::Fixed) continue;
			tLayer wLayer;
			wLayer.m_Widget = wChild;
			wLayer.m_Order = wChild->m_Order;
			wLayer.m_Z = 0;
			// Scroll bars stay above the page. A positioned z-index is its own layer.
			wLayer.m_Band = wChild->m_Fixed ? 3 : 1;
			tPositionCss wPosition = wChild->m_DelegatePos.m_PositionCss;
			tBool wPositioned = (wPosition == tPositionCss::Relative) || (wPosition == tPositionCss::Absolute);
			tFormatCss* wFormat = wChild->m_DelegateCss.RootFormat();
			if (wPositioned && (wFormat != nullptr) && wFormat->HasZIndex() && !wFormat->IsZIndexAuto()) {
				wLayer.m_Z = wFormat->ZIndex();
				wLayer.m_Band = (wLayer.m_Z < 0) ? 0 : 2;
			}
			wLayers.push_back(wLayer);
		}
		std::sort(wLayers.begin(), wLayers.end(), [](const tLayer& sA, const tLayer& sB) {
			if (sA.m_Band != sB.m_Band) return sA.m_Band < sB.m_Band;
			if (sA.m_Z != sB.m_Z) return sA.m_Z < sB.m_Z;
			return sA.m_Order < sB.m_Order;
		});
		for (auto& wLayer : wLayers) sOrder.push_back(wLayer.m_Widget);
	}

	void tWidget::PaintFixed(SkCanvas* sCanvas, tWidget* sRoot) {
		SkPoint wRoot;
		sRoot->PointChildToGlobal(0, 0, wRoot);
		SkPoint wOrigin;
		PointChildToGlobal(0, 0, wOrigin);
		for (auto wChild : m_ChildrenVector) {
			if (!wChild->Visible()) continue;
			if (wChild->m_DelegatePos.m_PositionCss == tPositionCss::Fixed) {
				// The canvas is in the window root's space. Shift it to this parent.
				sCanvas->save();
				sCanvas->translate(wOrigin.fX - wRoot.fX, wOrigin.fY - wRoot.fY);
				wChild->DelegatePaint(sCanvas);
				sCanvas->restore();
			}
			wChild->PaintFixed(sCanvas, sRoot);
		}
	}

	tWidget* tWidget::FixedAt(SkScalar sX, SkScalar sY) {
		tVectorWidget wChildren = m_ChildrenVector;
		for (tInt wIndex = static_cast<tInt>(wChildren.size()) - 1; wIndex >= 0; wIndex--) {
			tWidget* wChild = wChildren[static_cast<size_t>(wIndex)];
			if (!wChild->Visible()) continue;
			tWidget* wNested = wChild->FixedAt(sX, sY);
			if (wNested != nullptr) return wNested;
			if (wChild->m_DelegatePos.m_PositionCss != tPositionCss::Fixed) continue;
			SkPoint wLocal;
			wChild->PointGlobalToChild(sX, sY, wLocal);
			if (!wChild->m_DelegateCss.PointInMargin(wLocal)) continue;
			tWidget* wHit = wChild->WidgetAt(wLocal.fX, wLocal.fY);
			if (wHit != nullptr) return wHit;
		}
		return nullptr;
	}

	tWidget* tWidget::WidgetAt(SkScalar sX, SkScalar sY) {
		if (!Visible()) {
			return nullptr;
		}
		// The window asks the root in window coordinates. Fixed is on top of the page.
		if (m_Parent == nullptr) {
			tWidget* wFixed = FixedAt(sX, sY);
			if (wFixed != nullptr) return wFixed;
		}
		if (!m_DelegateCss.PointInMargin(SkPoint{ sX, sY })) {
			return nullptr;
		}
		SkPoint wScrollPos = ScrollPos();
		// Same order as the paint, walked from the top. TopChildren does not
		// change it: z-index and document order do.
		tVectorWidget wChildren;
		StackChildren(wChildren);
		for (tInt wIndex = static_cast<tInt>(wChildren.size()) - 1; wIndex >= 0; wIndex--) {
			tWidget* wChild = wChildren[static_cast<size_t>(wIndex)];
			SkScalar wX = sX - wChild->m_Position.fX;
			SkScalar wY = sY - wChild->m_Position.fY;
			if (!wChild->m_Fixed) {
				wX -= wScrollPos.fX;
				wY -= wScrollPos.fY;
			}
			tWidget* wHit = wChild->WidgetAt(wX, wY);
			if (wHit != nullptr) {
				return wHit;
			}
		}
		// A transparent layer keeps the mouse, but a hit test names the widget below.
		if (m_HitThrough) {
			return nullptr;
		}
		return this;
	}

	tBool  tWidget::DelegateMouseEvent(SkScalar sX, SkScalar sY, skui::InputState sState, skui::ModifierKey sModifierKey) {
		// Is Visible
		if (!Visible()) {
			return(false);
		}
		// The window asks the root in window coordinates. Fixed is on top of the page.
		if (m_Parent == nullptr) {
			tWidget* wFixed = FixedAt(sX, sY);
			if (wFixed != nullptr) {
				SkPoint wLocal;
				wFixed->PointGlobalToChild(sX, sY, wLocal);
				return wFixed->DelegateMouseEvent(wLocal.fX, wLocal.fY, sState, sModifierKey);
			}
		}
		// Use SkPath contains SkPoint
		if (!m_DelegateCss.PointInMargin(SkPoint{ sX, sY })) { return(false); }
		

		tWindow* wWindow = Window();
		// Same order as the paint, walked from the top. A scroll bar stays
		// above the page and is tested without the scroll offset.
		tVectorWidget wChildren;
		StackChildren(wChildren);
		SkPoint wScrollPos = ScrollPos();
		for (tInt wIndex = static_cast<tInt>(wChildren.size()) - 1; wIndex >= 0; wIndex--) {
			tWidget* wChild = wChildren[static_cast<size_t>(wIndex)];
			SkPoint wPos;
			wPos.fX = sX - wChild->m_Position.fX;
			wPos.fY = sY - wChild->m_Position.fY;
			if (!wChild->m_Fixed) {
				wPos.fX -= wScrollPos.fX;
				wPos.fY -= wScrollPos.fY;
			}
			if (wChild->DelegateMouseEvent(wPos.fX, wPos.fY, sState, sModifierKey)) {
				return(true);
			}
		}
		// stop propagation of modal ==========================================
		if (Window()->Modal() != nullptr) {
			if (!(this == Window()->Modal()) && !(Window()->IsChildrenModal(this))) 
				return(false);
		}

		// Apply format =======================================================
		tWidget* wLastHover = wWindow->Hover();
		if (wLastHover != this) {
			if (wLastHover != nullptr) {
				wLastHover->DropHoverFormat();
				wWindow->Hover(nullptr);
			}
			// :focus stays only while the pointer is outside. :hover applies on entry,
			// including when the widget is already focused and has no :focus rule.
			// A latched :active (toggle, open menu button) stays pressed under the pointer.
			// A disabled widget keeps :disabled and still absorbs the hit.
			tBool wActiveHoldsStyle = (RestingFormat() == "active");
			tBool wFocusHoldsStyle = (this == wWindow->Focus()) && this->HasSpeudoClass("focus");
			if (wActiveHoldsStyle) {
				wWindow->Hover(this);
			} else if (!wFocusHoldsStyle) {
				if (IsEnabled() && this->HasSpeudoClass("hover")) {
					this->ApplyFormat("hover");
				}
				wWindow->Hover(this);
			}
		}
		if (!IsEnabled()) {
			return(true);
		}
		return(MouseEvent(sX, sY, sState, sModifierKey));
	}

}; // end of namespace SkUI


