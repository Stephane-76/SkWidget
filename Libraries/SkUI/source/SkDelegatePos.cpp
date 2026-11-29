#include "../include/SkDelegatePos.hpp"
#include "../include/SkWidget.hpp"
#include "../include/SkWindow.hpp"

#include <vector>

namespace SkUI {

#define _DebugPos

	tDelegatePos::tDelegatePos() : tClass(), m_Measuring(false), m_Rect(), m_Display(tDisplay::Top), m_PositionCss(tPositionCss::NotSet), m_DisplayNone(false), m_FlexGrow(0), m_FlexShrink(1), m_FlexBasis(), m_Layout(tLayout::Edge), m_FlexDirection(tFlexDirection::Row), m_FlexWrap(false), m_JustifyContent(tJustifyContent::Start), m_AlignItems(tAlignItems::Stretch), m_RowGap(), m_ColumnGap(), m_FieldRect(),
		m_GridColumns(), m_GridRows(), m_JustifyItems(tAlignItems::Stretch), m_AlignContent(tAlignItems::Start), m_GridColumn(0), m_GridColumnSpan(1), m_GridColumnEnd(0), m_GridRow(0), m_GridRowSpan(1), m_GridRowEnd(0), m_Explicit(0) {}
	tDelegatePos::~tDelegatePos() {}

	void tDelegatePos::GridTemplateColumns(const tGridTracks& sTracks) { m_GridColumns = sTracks; m_Explicit |= eGridColumns; }
	void tDelegatePos::GridTemplateRows(const tGridTracks& sTracks) { m_GridRows = sTracks; m_Explicit |= eGridRows; }
	void tDelegatePos::JustifyItems(tAlignItems sAlign) { m_JustifyItems = sAlign; m_Explicit |= eJustifyItems; }
	void tDelegatePos::AlignContent(tAlignItems sAlign) { m_AlignContent = sAlign; m_Explicit |= eAlignContent; }

	namespace {
		tLayout LayoutFromCss(tDisplayCss sValue) {
			switch (sValue) {
			case tDisplayCss::Block: return tLayout::Block;
			case tDisplayCss::Inline: return tLayout::Inline;
			case tDisplayCss::InlineBlock: return tLayout::InlineBlock;
			case tDisplayCss::Flex: return tLayout::Flex;
			case tDisplayCss::Grid: return tLayout::Grid;
			default: return tLayout::Edge;
			}
		}
		tJustifyContent JustifyFromCss(tJustifyCss sValue) {
			switch (sValue) {
			case tJustifyCss::End: return tJustifyContent::End;
			case tJustifyCss::Center: return tJustifyContent::Center;
			case tJustifyCss::SpaceBetween: return tJustifyContent::SpaceBetween;
			case tJustifyCss::SpaceAround: return tJustifyContent::SpaceAround;
			case tJustifyCss::SpaceEvenly: return tJustifyContent::SpaceEvenly;
			default: return tJustifyContent::Start;
			}
		}
		tAlignItems AlignFromCss(tAlignCss sValue) {
			switch (sValue) {
			case tAlignCss::Start: return tAlignItems::Start;
			case tAlignCss::End: return tAlignItems::End;
			case tAlignCss::Center: return tAlignItems::Center;
			default: return tAlignItems::Stretch;
			}
		}
	}

	void tDelegatePos::ApplyLayoutCss(tFormatCss* sFormat) {
		if (sFormat == nullptr) return;
		const tLayoutCss& wCss = static_cast<const tFormatCss*>(sFormat)->LayoutCss();
		// Position is not an XML attribute. NotSet puts the widget back in the flow.
		m_PositionCss = wCss.Position();
		// The flex item fields and display:none come back to their defaults when the
		// rule drops them, like position.
		m_DisplayNone = (wCss.Display() == tDisplayCss::None);
		m_FlexGrow = (wCss.FlexGrow() >= 0) ? wCss.FlexGrow() : 0;
		m_FlexShrink = (wCss.FlexShrink() >= 0) ? wCss.FlexShrink() : 1;
		m_FlexBasis = wCss.FlexBasis();
		if (wCss.IsEmpty()) return;
		// Direct writes: the setters would mark the field explicit. display:none hides the
		// widget and leaves the way it lays out its children alone.
		if (!(m_Explicit & eLayout) && (wCss.Display() != tDisplayCss::NotSet) && !m_DisplayNone) {
			m_Layout = LayoutFromCss(wCss.Display());
		}
		if (!(m_Explicit & eFlexDirection) && (wCss.FlexDirection() != tFlexDirectionCss::NotSet)) {
			m_FlexDirection = (wCss.FlexDirection() == tFlexDirectionCss::Column) ? tFlexDirection::Column : tFlexDirection::Row;
		}
		if (!(m_Explicit & eFlexWrap) && (wCss.FlexWrap() != tFlexWrapCss::NotSet)) {
			m_FlexWrap = (wCss.FlexWrap() == tFlexWrapCss::Wrap);
		}
		if (!(m_Explicit & eJustifyContent) && (wCss.JustifyContent() != tJustifyCss::NotSet)) {
			m_JustifyContent = JustifyFromCss(wCss.JustifyContent());
		}
		if (!(m_Explicit & eAlignItems) && (wCss.AlignItems() != tAlignCss::NotSet)) {
			m_AlignItems = AlignFromCss(wCss.AlignItems());
		}
		if (!(m_Explicit & eJustifyItems) && (wCss.JustifyItems() != tAlignCss::NotSet)) {
			m_JustifyItems = AlignFromCss(wCss.JustifyItems());
		}
		if (!(m_Explicit & eAlignContent) && (wCss.AlignContent() != tAlignCss::NotSet)) {
			m_AlignContent = AlignFromCss(wCss.AlignContent());
		}
		if (!(m_Explicit & eRowGap) && !tUnitCss(wCss.RowGap()).Empty()) {
			m_RowGap = wCss.RowGap();
		}
		if (!(m_Explicit & eColumnGap) && !tUnitCss(wCss.ColumnGap()).Empty()) {
			m_ColumnGap = wCss.ColumnGap();
		}
		if (!(m_Explicit & eGridColumns) && !wCss.GridTemplateColumns().empty()) {
			m_GridColumns = tWidget::GridTracksFromText(wCss.GridTemplateColumns().c_str());
		}
		if (!(m_Explicit & eGridRows) && !wCss.GridTemplateRows().empty()) {
			m_GridRows = tWidget::GridTracksFromText(wCss.GridTemplateRows().c_str());
		}
		if (!(m_Explicit & eGridColumn) && !wCss.GridColumn().empty()) {
			tWidget::GridPlacementFromText(wCss.GridColumn().c_str(), m_GridColumn, m_GridColumnSpan, m_GridColumnEnd);
		}
		if (!(m_Explicit & eGridRow) && !wCss.GridRow().empty()) {
			tWidget::GridPlacementFromText(wCss.GridRow().c_str(), m_GridRow, m_GridRowSpan, m_GridRowEnd);
		}
	}
	void tDelegatePos::GridColumn(tInt sStart, tInt sSpan, tInt sEnd) {
		m_GridColumn = (sStart > 0) ? sStart : 0;
		m_GridColumnSpan = (sSpan > 0) ? sSpan : 1;
		m_GridColumnEnd = (sEnd < 0) ? sEnd : 0;
		m_Explicit |= eGridColumn;
	}
	void tDelegatePos::GridRow(tInt sStart, tInt sSpan, tInt sEnd) {
		m_GridRow = (sStart > 0) ? sStart : 0;
		m_GridRowSpan = (sSpan > 0) ? sSpan : 1;
		m_GridRowEnd = (sEnd < 0) ? sEnd : 0;
		m_Explicit |= eGridRow;
	}

	void tDelegatePos::Display(tDisplay sDisplay) {
		m_Display = sDisplay;
	}

	void tDelegatePos::Layout(tLayout sLayout) { m_Layout = sLayout; m_Explicit |= eLayout; }
	void tDelegatePos::FlexDirection(tFlexDirection sDirection) { m_FlexDirection = sDirection; m_Explicit |= eFlexDirection; }
	void tDelegatePos::FlexWrap(tBool sWrap) { m_FlexWrap = sWrap; m_Explicit |= eFlexWrap; }
	void tDelegatePos::JustifyContent(tJustifyContent sJustify) { m_JustifyContent = sJustify; m_Explicit |= eJustifyContent; }
	void tDelegatePos::AlignItems(tAlignItems sAlign) { m_AlignItems = sAlign; m_Explicit |= eAlignItems; }
	void tDelegatePos::Gap(tUnitCss sGap) { m_RowGap = sGap; m_ColumnGap = sGap; m_Explicit |= eRowGap | eColumnGap; }
	void tDelegatePos::RowGap(tUnitCss sGap) { m_RowGap = sGap; m_Explicit |= eRowGap; }
	void tDelegatePos::ColumnGap(tUnitCss sGap) { m_ColumnGap = sGap; m_Explicit |= eColumnGap; }

	void tDelegatePos::Rect(SkRect sRect) { 
		m_Rect = sRect;	
		m_FieldRect = m_Rect; // Init Placement
	}

	void CoutRect(SkRect sRect) {
		cout << " Top " << sRect.fTop;
		cout << " Left " << sRect.fLeft;
		cout << " Right " << sRect.fTop;
		cout << " Bottom " << sRect.fLeft;
		cout << endl;
	}

	void tDelegatePos::Normalyze() {
		if (m_FieldRect.fRight < m_FieldRect.fLeft) m_FieldRect.fRight = m_FieldRect.fLeft;
		if (m_FieldRect.fBottom < m_FieldRect.fTop) m_FieldRect.fBottom = m_FieldRect.fTop;
	}

	SkScalar ExplicitOrStretch(tUnitCss sUnit, SkScalar sZoom, SkScalar sParent, SkScalar sStretch);

	// 0 left, 1 top, 2 right, 3 bottom. Empty when the rule did not write the property.
	tUnitCss PositionInset(tWidget* sWidget, tInt sSide) {
		tFormatCss* wRaw = sWidget->Format();
		if (wRaw == nullptr) return tUnitCss();
		const tFormatCss* wFormat = wRaw;
		const tLayoutCss& wCss = wFormat->LayoutCss();
		switch (sSide) {
		case 0: return wCss.Left();
		case 1: return wCss.Top();
		case 2: return wCss.Right();
		case 3: return wCss.Bottom();
		default: return tUnitCss();
		}
	}

	// XML owns the whole axis when it writes either side. A lone right must not
	// lose to a stylesheet left, and the same for bottom against top.
	void AxisInsets(tWidget* sWidget, tBool sVertical, tUnitCss sXmlStart, tUnitCss sXmlEnd, tUnitCss& sStart, tUnitCss& sEnd) {
		tBool wXmlStart = !tUnitCss(sXmlStart).Empty();
		tBool wXmlEnd = !tUnitCss(sXmlEnd).Empty();
		if (wXmlStart || wXmlEnd) {
			sStart = wXmlStart ? sXmlStart : tUnitCss();
			sEnd = wXmlEnd ? sXmlEnd : tUnitCss();
			return;
		}
		sStart = PositionInset(sWidget, sVertical ? 1 : 0);
		sEnd = PositionInset(sWidget, sVertical ? 3 : 2);
	}

	// left and top shift one way, right and bottom the other.
	SkScalar RelativeShift(tWidget* sWidget, tBool sVertical, SkScalar sBox, tUnitCss sXmlStart, tUnitCss sXmlEnd) {
		tUnitCss wStart;
		tUnitCss wEnd;
		AxisInsets(sWidget, sVertical, sXmlStart, sXmlEnd, wStart, wEnd);
		if (!tUnitCss(wStart).Empty()) return ExplicitOrStretch(wStart, sWidget->Zoom(), sBox, 0);
		if (!tUnitCss(wEnd).Empty()) return -ExplicitOrStretch(wEnd, sWidget->Zoom(), sBox, 0);
		return 0;
	}

	// sPos is the containing-box origin. Both edges and an auto size stretch the widget.
	// A written start wins when the size is already known. right and bottom place the far edge.
	void ApplyInset(tWidget* sWidget, tBool sVertical, SkScalar sBox, tUnitCss sXmlStart, tUnitCss sXmlEnd, SkScalar& sPos, SkScalar& sSize, tBool sSizeKnown) {
		tUnitCss wStart;
		tUnitCss wEnd;
		AxisInsets(sWidget, sVertical, sXmlStart, sXmlEnd, wStart, wEnd);
		tBool wHasStart = !tUnitCss(wStart).Empty();
		tBool wHasEnd = !tUnitCss(wEnd).Empty();
		SkScalar wStartPx = wHasStart ? ExplicitOrStretch(wStart, sWidget->Zoom(), sBox, 0) : 0;
		SkScalar wEndPx = wHasEnd ? ExplicitOrStretch(wEnd, sWidget->Zoom(), sBox, 0) : 0;
		if (!sSizeKnown && wHasStart && wHasEnd) {
			sSize = sBox - wStartPx - wEndPx;
			if (sSize < 0) sSize = 0;
		}
		if (wHasStart) sPos += wStartPx;
		else if (wHasEnd) sPos += sBox - sSize - wEndPx;
	}

	// An empty unit is auto and takes sStretch. 0px is a real zero. A percent is a share of the parent.
	SkScalar ExplicitOrStretch(tUnitCss sUnit, SkScalar sZoom, SkScalar sParent, SkScalar sStretch) {
		if (sUnit.Empty()) {
			return sStretch;
		}
		if (sUnit.Unit() == tUnitMetrics::percent) {
			return sUnit.SizePixels(sParent);
		}
		return sUnit.Pixels() * sZoom;
	}

	// Auto only. A written length, including 0px, stays fixed.
	tBool Grows(tUnitCss sUnit) {
		return sUnit.Empty();
	}

	SkScalar FlowSize(tWidget* sWidget, tUnitCss sUnit, SkScalar sParent, SkScalar sFree, tBool sWidth) {
		return sWidget->ClampAxis(ExplicitOrStretch(sUnit, sWidget->Zoom(), sParent, sFree), sParent, sWidth);
	}

	void tDelegatePos::WidgetPosAndRect(tWidget* sWidget) {
		// onResize skips the update when m_Size is already the new size, and then
		// the cached bitmap is left in place. Remember the previous size and put
		// it back just before that call. A splitter drag hits this path.
		SkPoint wPreviousSize = sWidget->m_Size;
		// Percent is a share of the parent content box. Pixels() treats 50% as a length.
		if (sWidget->m_UnitWidth.Unit() == tUnitMetrics::percent) {
			sWidget->m_Size.fX = sWidget->m_UnitWidth.SizePixels(m_Rect.width());
		}
		if (sWidget->m_UnitHeight.Unit() == tUnitMetrics::percent) {
			sWidget->m_Size.fY = sWidget->m_UnitHeight.SizePixels(m_Rect.height());
		}
		switch (sWidget->m_DelegatePos.m_Display) {
		case tDisplay::Top: {
#ifdef DebugPos
			cout << "Top  :" << sWidget->Id();
#endif
			// A percent height fills what the fixed bands left, not the whole parent.
			if (sWidget->m_UnitHeight.Unit() == tUnitMetrics::percent) {
				sWidget->m_Size.fY = sWidget->m_UnitHeight.SizePixels(m_FieldRect.height());
			}
			SkScalar wWidth = 0;
			SkScalar wHeight = 0;
			if (!DefiniteSize(sWidget, true, m_FieldRect.width(), wWidth)) {
				wWidth = sWidget->ClampAxis(ExplicitOrStretch(sWidget->m_UnitWidth, sWidget->Zoom(), m_Rect.width(), m_FieldRect.width()), m_Rect.width(), true);
			}
			if (!DefiniteSize(sWidget, false, m_FieldRect.height(), wHeight)) {
				wHeight = ContentHeight(sWidget, wWidth);
			}
			sWidget->m_Size.fX = wWidth;
			sWidget->m_Size.fY = wHeight;
			sWidget->m_Position.fX = m_FieldRect.fLeft;
			sWidget->m_Position.fY = m_FieldRect.fTop;
			ShiftRelative(sWidget);
			m_FieldRect.fTop += wHeight-1;
			Normalyze();
			sWidget->m_Size = wPreviousSize;
			sWidget->onResize(wWidth, wHeight);
#ifdef DebugPos
			CoutRect(m_FieldRect);
#endif
			break;
		}
		case tDisplay::Bottom: {
#ifdef DebugPos
			cout << "Bottom  :" << sWidget->Id();
#endif
			if (sWidget->m_UnitHeight.Unit() == tUnitMetrics::percent) {
				sWidget->m_Size.fY = sWidget->m_UnitHeight.SizePixels(m_FieldRect.height());
			}
			SkScalar wWidth = 0;
			SkScalar wHeight = 0;
			if (!DefiniteSize(sWidget, true, m_FieldRect.width(), wWidth)) {
				wWidth = sWidget->ClampAxis(ExplicitOrStretch(sWidget->m_UnitWidth, sWidget->Zoom(), m_Rect.width(), m_FieldRect.width()), m_Rect.width(), true);
			}
			if (!DefiniteSize(sWidget, false, m_FieldRect.height(), wHeight)) {
				wHeight = ContentHeight(sWidget, wWidth);
			}
			sWidget->m_Size.fX = wWidth;
			sWidget->m_Size.fY = wHeight;
			sWidget->m_Position.fX = m_FieldRect.fLeft;
			sWidget->m_Position.fY = SkMax(m_FieldRect.fBottom - wHeight,0);
			ShiftRelative(sWidget);
			
			m_FieldRect.fBottom -= wHeight-1;
			if (m_FieldRect.fBottom < 0) m_FieldRect.fBottom = 0;
			Normalyze();
			sWidget->m_Size = wPreviousSize;
			sWidget->onResize(wWidth, wHeight);

#ifdef DebugPos
			CoutRect(m_FieldRect);
#endif
			break;
		}
		case tDisplay::Left: {
#ifdef DebugPos
			cout << "Left  :" << sWidget->Id();
#endif
			SkScalar wWidth = 0;
			if (!DefiniteSize(sWidget, true, m_Rect.width(), wWidth)) {
				wWidth = ContentWidth(sWidget, m_Rect.width());
			}
			SkScalar wHeight = sWidget->ClampAxis(m_FieldRect.height(), m_Rect.height(), false);
			sWidget->m_Size.fX = wWidth;
			sWidget->m_Size.fY = wHeight;
			sWidget->m_Position.fX = m_FieldRect.fLeft;
			sWidget->m_Position.fY = m_FieldRect.fTop;
			ShiftRelative(sWidget);
			m_FieldRect.fLeft += wWidth-1;
			Normalyze();
			sWidget->m_Size = wPreviousSize;
			sWidget->onResize(wWidth, wHeight);
#ifdef DebugPos
			CoutRect(m_FieldRect);
#endif
			break;
		}
		case tDisplay::Right: {
#ifdef DebugPos
			cout << "Right  :" << sWidget->Id();
#endif
			SkScalar wWidth = 0;
			if (!DefiniteSize(sWidget, true, m_Rect.width(), wWidth)) {
				wWidth = ContentWidth(sWidget, m_Rect.width());
			}
			SkScalar wHeight = sWidget->ClampAxis(m_FieldRect.height(), m_Rect.height(), false);
			sWidget->m_Size.fX = wWidth;
			sWidget->m_Size.fY = wHeight;
			sWidget->m_Position.fX = SkMax(m_FieldRect.fRight - wWidth,0);
			sWidget->m_Position.fY = m_FieldRect.fTop;
			ShiftRelative(sWidget);
			m_FieldRect.fRight -= wWidth-1;
			if (m_FieldRect.fRight < 0) m_FieldRect.fRight = 0;
			Normalyze();
			sWidget->m_Size = wPreviousSize;
			sWidget->onResize(wWidth, wHeight);
#ifdef DebugPos
			CoutRect(m_FieldRect);
#endif
			break;
		};
		case tDisplay::Client: {
#ifdef DebugPos
			cout << "Client  :" << sWidget->Id();
#endif
			SkScalar wWidth = sWidget->ClampAxis(m_FieldRect.width(), m_Rect.width(), true);
			SkScalar wHeight = sWidget->ClampAxis(m_FieldRect.height(), m_Rect.height(), false);
			sWidget->m_Position.fX = m_FieldRect.fLeft;
			sWidget->m_Position.fY = m_FieldRect.fTop;
			ShiftRelative(sWidget);
			sWidget->m_Size = wPreviousSize;
			sWidget->onResize(wWidth, wHeight);
#ifdef DebugPos
			CoutRect(m_FieldRect);
#endif
			break;
		}
		case tDisplay::Center: {
#ifdef DebugPos
			cout << "Center  :" << sWidget->Id();
#endif
			sWidget->m_Size.fX = sWidget->ClampAxis(sWidget->m_Size.fX, m_Rect.width(), true);
			sWidget->m_Size.fY = sWidget->ClampAxis(sWidget->m_Size.fY, m_Rect.height(), false);
			SkScalar wWidth2= sWidget->Width() /2;
			SkScalar wHeight2= sWidget->Height() /2;
			SkScalar wCenterX = m_FieldRect.fLeft + m_FieldRect.width() / 2;
			SkScalar wCenterY = m_FieldRect.fTop + m_FieldRect.height() / 2;

			sWidget->m_Position.fX = wCenterX - wWidth2;
			sWidget->m_Position.fY = wCenterY - wHeight2;
			ShiftRelative(sWidget);
#ifdef DebugPos
			CoutRect(m_FieldRect);
#endif
			break;
		}
		case tDisplay::Absolute: {
			// position:absolute and fixed are placed afterwards, from the same insets.
			tPositionCss wPosition = sWidget->m_DelegatePos.m_PositionCss;
			if ((wPosition == tPositionCss::Absolute) || (wPosition == tPositionCss::Fixed)) {
				break;
			}
			// A drop with every side on auto stays where it was put. A written
			// right or bottom anchors that edge when left or top is auto.
			tBool wHasX = !sWidget->m_UnitX.Empty() || !sWidget->m_UnitRight.Empty();
			tBool wHasY = !sWidget->m_UnitY.Empty() || !sWidget->m_UnitBottom.Empty();
			if (!wHasX && !wHasY) {
				if (wPosition == tPositionCss::Relative) {
					sWidget->m_Position.fX = m_Rect.fLeft;
					sWidget->m_Position.fY = m_Rect.fTop;
					ShiftRelative(sWidget);
				}
				break;
			}
			EnsureFormat(sWidget);
			SkScalar wWidth = sWidget->Width();
			SkScalar wHeight = sWidget->Height();
			SkScalar wSize = 0;
			tBool wWidthSet = DefiniteSize(sWidget, true, m_Rect.width(), wSize);
			if (wWidthSet) wWidth = wSize;
			tBool wHeightSet = DefiniteSize(sWidget, false, m_Rect.height(), wSize);
			if (wHeightSet) wHeight = wSize;
			SkScalar wX = sWidget->m_Position.fX;
			SkScalar wY = sWidget->m_Position.fY;
			if (wHasX) {
				wX = m_Rect.fLeft;
				ApplyInset(sWidget, false, m_Rect.width(), sWidget->m_UnitX, sWidget->m_UnitRight, wX, wWidth, wWidthSet);
			}
			if (wHasY) {
				wY = m_Rect.fTop;
				ApplyInset(sWidget, true, m_Rect.height(), sWidget->m_UnitY, sWidget->m_UnitBottom, wY, wHeight, wHeightSet);
			}
			sWidget->m_Position.fX = wX;
			sWidget->m_Position.fY = wY;
			sWidget->m_Size = wPreviousSize;
			sWidget->onResize(wWidth, wHeight);
			break;
		}
		case tDisplay::Css:
		default: {
			// This dock slot keeps the widget where it is. A relative one still
			// takes its offset from that static corner, once per layout.
			if (sWidget->m_DelegatePos.m_PositionCss == tPositionCss::Relative) {
				sWidget->m_Position.fX = m_Rect.fLeft;
				sWidget->m_Position.fY = m_Rect.fTop;
				ShiftRelative(sWidget);
			}
			break;
		}
		}
#ifdef DebugPos
		cout << "SetPos :" << sWidget->Id() << " Pos " << sWidget->m_Position.fX << ":"<< sWidget->m_Position.fY  << " Size " << sWidget->m_Size.fX << ":"<< sWidget->m_Size.fY << endl;
#endif				
		if (sWidget->m_Size.fX < 0) sWidget->m_Size.fX = 0;
		if (sWidget->m_Size.fY < 0) sWidget->m_Size.fY = 0;

	}

	// As on the web, gap only applies to flex and grid containers. Block, inline and
	// inline-block flows ignore it.
	SkScalar tDelegatePos::RowGapPixels(tWidget* sParent) {
		if (m_Layout != tLayout::Flex && m_Layout != tLayout::Grid) return 0;
		return ExplicitOrStretch(m_RowGap, sParent->Zoom(), m_Rect.height(), 0);
	}

	SkScalar tDelegatePos::ColumnGapPixels(tWidget* sParent) {
		if (m_Layout != tLayout::Flex && m_Layout != tLayout::Grid) return 0;
		return ExplicitOrStretch(m_ColumnGap, sParent->Zoom(), m_Rect.width(), 0);
	}

	void tDelegatePos::ShiftRelative(tWidget* sWidget) {
		if (sWidget->m_DelegatePos.m_PositionCss != tPositionCss::Relative) return;
		EnsureFormat(sWidget);
		sWidget->m_Position.fX += RelativeShift(sWidget, false, m_Rect.width(), sWidget->m_UnitX, sWidget->m_UnitRight);
		sWidget->m_Position.fY += RelativeShift(sWidget, true, m_Rect.height(), sWidget->m_UnitY, sWidget->m_UnitBottom);
	}

	void tDelegatePos::Place(tWidget* sWidget, SkScalar sX, SkScalar sY, SkScalar sWidth, SkScalar sHeight) {
		sWidget->m_Position.fX = sX;
		sWidget->m_Position.fY = sY;
		ShiftRelative(sWidget);
		sWidget->onResize(sWidth, sHeight);
	}

	// The first layout runs before ApplyFormat, so the rule may still be missing.
	void tDelegatePos::EnsureFormat(tWidget* sWidget) {
		if (sWidget->m_DelegateCss.Format() != nullptr) return;
		if (sWidget->Window() == nullptr || sWidget->Window()->FormatRoot() == nullptr) return;
		sWidget->m_DelegateCss.InitFormat(sWidget->Window()->FormatRoot(), sWidget->StyleClass(), sWidget->StyleId(), "", sWidget->ScreenScope());
		// A child measured before its own ApplyFormat still lays out as its rule says.
		sWidget->m_DelegatePos.ApplyLayoutCss(sWidget->m_DelegateCss.RootFormat());
	}

	// Clears the flag even when a later return is added.
	struct tMeasureGuard {
		tBool& m_Flag;
		tMeasureGuard(tBool& sFlag) : m_Flag(sFlag) { m_Flag = true; }
		~tMeasureGuard() { m_Flag = false; }
	};

	tBool tDelegatePos::DefiniteSize(tWidget* sWidget, tBool sWidth, SkScalar sParent, SkScalar& sSize) {
		tUnitCss wUnit = sWidth ? sWidget->m_UnitWidth : sWidget->m_UnitHeight;
		if (wUnit.Empty()) {
			EnsureFormat(sWidget);
			tFormatCss* wFormat = sWidget->m_DelegateCss.Format();
			if (wFormat != nullptr) {
				wUnit = sWidth ? wFormat->Width() : wFormat->Height();
			}
		}
		if (wUnit.Empty()) return false;
		sSize = FlowSize(sWidget, wUnit, sParent, 0, sWidth);
		return true;
	}

	SkRect tDelegatePos::ContentChrome(tWidget* sWidget, SkScalar sWidth) {
		EnsureFormat(sWidget);
		if (sWidth < 0) sWidth = 0;
		sWidget->m_Size.fX = sWidth;
		sWidget->m_DelegateCss.Rect(SkRect::MakeWH(sWidth, sWidget->m_Size.fY));
		sWidget->m_DelegateCss.SetMarginBorderAndPadding(sWidget);
		return sWidget->m_DelegateCss.MarginBorderPaddingRect();
	}

	SkScalar tDelegatePos::ContentWidth(tWidget* sWidget, SkScalar sAvailable) {
		if (sWidget->m_DelegatePos.m_Measuring) return sWidget->m_Size.fX;
		tMeasureGuard wGuard(sWidget->m_DelegatePos.m_Measuring);
		// ContentChrome writes a stand-in box. The real one comes back afterwards,
		// or a later layout that keeps the same size paints the stand-in.
		SkScalar wSavedX = sWidget->m_Size.fX;
		SkScalar wSavedY = sWidget->m_Size.fY;
		SkRect wSavedRect = sWidget->m_DelegateCss.Rect();
		SkScalar wTextW = 0;
		SkScalar wTextH = 0;
		EnsureFormat(sWidget);
		sWidget->IntrinsicText(wTextW, wTextH);
		SkRect wChrome = ContentChrome(sWidget, sAvailable > 0 ? sAvailable : wTextW);
		SkScalar wInner = wTextW;
		tDelegatePos& wPos = sWidget->m_DelegatePos;
		if (wPos.m_Layout == tLayout::Grid && !sWidget->m_ChildrenVector.empty()) {
			SkScalar wInnerAvailable = (sAvailable > 0) ? sAvailable - wChrome.fLeft - wChrome.fRight : 0;
			wInner = wPos.GridIntrinsicWidth(sWidget, wInnerAvailable);
		} else if (!sWidget->m_ChildrenVector.empty()) {
			tBool wRow = wPos.m_Layout == tLayout::Inline || wPos.m_Layout == tLayout::InlineBlock ||
				(wPos.m_Layout == tLayout::Flex && wPos.m_FlexDirection != tFlexDirection::Column);
			SkScalar wGap = wPos.ColumnGapPixels(sWidget);
			SkScalar wSum = 0;
			SkScalar wMax = 0;
			tBool wFirst = true;
			for (auto wChild : sWidget->m_ChildrenVector) {
				if (!wChild->InFlow()) continue;
				SkScalar wChildW = wChild->m_UnitWidth.Empty() ? wPos.ContentWidth(wChild, sAvailable) : FlowSize(wChild, wChild->m_UnitWidth, sAvailable, 0, true);
				if (wChildW > wMax) wMax = wChildW;
				if (!wFirst) wSum += wGap;
				wFirst = false;
				wSum += wChildW;
			}
			wInner = wRow ? wSum : wMax;
		}
		SkScalar wWidth = wChrome.fLeft + wInner + wChrome.fRight;
		if (wWidth < 0) wWidth = 0;
		wWidth = sWidget->ClampAxis(wWidth, sAvailable > 0 ? sAvailable : wWidth, true);
		// Shrink-to-fit: the content width does not exceed the containing block.
		if (sAvailable > 0 && wWidth > sAvailable) wWidth = sAvailable;
		sWidget->m_Size.fX = wSavedX;
		sWidget->m_Size.fY = wSavedY;
		sWidget->m_DelegateCss.Rect(wSavedRect);
		sWidget->SetMarginBorderAndPadding();
		return wWidth;
	}

	SkScalar tDelegatePos::ContentHeight(tWidget* sWidget, SkScalar sWidth) {
		if (sWidget->m_DelegatePos.m_Measuring) return sWidget->m_Size.fY;
		tMeasureGuard wGuard(sWidget->m_DelegatePos.m_Measuring);
		if (sWidth < 0) sWidth = 0;
		// Same stand-in as ContentWidth. Restoring the box keeps the border on
		// the size the layout already gave this widget.
		SkScalar wSavedX = sWidget->m_Size.fX;
		SkScalar wSavedY = sWidget->m_Size.fY;
		SkRect wSavedRect = sWidget->m_DelegateCss.Rect();
		sWidget->m_Size.fY = 0;
		SkRect wChrome = ContentChrome(sWidget, sWidth);
		sWidth = sWidget->m_Size.fX;
		SkScalar wInnerW = sWidth - wChrome.fLeft - wChrome.fRight;
		if (wInnerW < 0) wInnerW = 0;
		SkScalar wStack = 0;
		if (sWidget->m_ChildrenVector.empty()) {
			SkScalar wTextW = 0;
			sWidget->IntrinsicText(wTextW, wStack);
		} else {
			tDelegatePos& wPos = sWidget->m_DelegatePos;
			SkRect wSaved = wPos.m_Rect;
			wPos.Rect(SkRect::MakeLTRB(wChrome.fLeft, wChrome.fTop, wChrome.fLeft + wInnerW, wChrome.fTop));
			wPos.SetChildrenPosAndRect(sWidget);
			for (auto wChild : sWidget->m_ChildrenVector) {
				if (!wChild->InFlow()) continue;
				SkScalar wBottom = wChild->m_Position.fY + wChild->m_Size.fY - wChrome.fTop;
				if (wBottom > wStack) wStack = wBottom;
			}
			wPos.Rect(wSaved);
		}
		sWidget->m_Size.fX = wSavedX;
		sWidget->m_Size.fY = wSavedY;
		sWidget->m_DelegateCss.Rect(wSavedRect);
		sWidget->SetMarginBorderAndPadding();
		SkScalar wHeight = wChrome.fTop + wStack + wChrome.fBottom;
		if (wHeight < 0) wHeight = 0;
		return sWidget->ClampAxis(wHeight, wHeight, false);
	}

	void tDelegatePos::FitToChildren(tWidget* sWidget) {
		if (sWidget->m_ChildrenVector.empty()) return;
		// A written height is the slot. Auto grows until the wrapped lines fit.
		SkScalar wNeed = 0;
		if (!DefiniteSize(sWidget, false, sWidget->m_Size.fY, wNeed)) {
			SkRect wChrome = sWidget->m_DelegateCss.MarginBorderPaddingRect();
			for (auto wChild : sWidget->m_ChildrenVector) {
				if (!wChild->InFlow()) continue;
				SkScalar wBottom = wChild->m_Position.fY + wChild->m_Size.fY + wChrome.fBottom;
				if (wBottom > wNeed) wNeed = wBottom;
			}
		}
		if (wNeed <= sWidget->m_Size.fY) return;
		sWidget->m_Size.fY = wNeed;
		sWidget->SetMarginBorderAndPadding();
	}

	void tDelegatePos::Reflow(tWidget* sParent) {
		if (m_Layout != tLayout::Block) return;
		// Hit testing moves a child to the end of the vector. Stacking follows document order.
		tWidget::tVectorWidget wChildren = sParent->m_ChildrenVector;
		sParent->RenumOrder(wChildren);
		SkScalar wGap = RowGapPixels(sParent);
		SkScalar wY = m_Rect.fTop;
		tBool wFirst = true;
		for (auto wChild : wChildren) {
			if (!wChild->InFlow()) continue;
			FitToChildren(wChild);
			if (!wFirst) wY += wGap;
			wFirst = false;
			wChild->m_Position.fY = wY;
			if (wChild->m_DelegatePos.m_PositionCss == tPositionCss::Relative) {
				wChild->m_Position.fY += RelativeShift(wChild, true, m_Rect.height(), wChild->m_UnitY, wChild->m_UnitBottom);
			}
			wY += wChild->m_Size.fY;
		}
	}

	// Fixed items keep their size. An item that does not fit starts the next line.
	void tDelegatePos::PackFlexLines(tWidget* sParent, tBool sColumn, tBool sWrap, SkScalar sGap, SkScalar sMain, SkScalar sCross, std::vector<tFlexLine>& sLines) {
		tWidget::tVectorWidget wChildren = sParent->m_ChildrenVector;
		sParent->RenumOrder(wChildren);
		tFlexLine wLine = { {}, 0, 0, 0 };
		auto wFlush = [&]() {
			if (wLine.m_Items.empty()) return;
			sLines.push_back(wLine);
			wLine = { {}, 0, 0, 0 };
		};
		for (auto wChild : wChildren) {
			if (!wChild->InFlow()) continue;
			// flex-basis gives the starting main size. Without one, a written XML or CSS
			// length stays fixed and auto is the content size.
			EnsureFormat(wChild);
			tDelegatePos& wItemPos = wChild->m_DelegatePos;
			tBool wHasBasis = !wItemPos.m_FlexBasis.Empty();
			SkScalar wWidth = 0;
			SkScalar wHeight = 0;
			SkScalar wWidthParent = sColumn ? sCross : sMain;
			SkScalar wHeightParent = sColumn ? sMain : sCross;
			if (wHasBasis && !sColumn) {
				wWidth = FlowSize(wChild, wItemPos.m_FlexBasis, wWidthParent, 0, true);
			} else if (!DefiniteSize(wChild, true, wWidthParent, wWidth)) {
				wWidth = ContentWidth(wChild, wWidthParent);
			}
			if (wHasBasis && sColumn) {
				wHeight = FlowSize(wChild, wItemPos.m_FlexBasis, wHeightParent, 0, false);
			} else if (!DefiniteSize(wChild, false, wHeightParent, wHeight)) {
				wHeight = ContentHeight(wChild, wWidth);
			}
			SkScalar wMain = sColumn ? wHeight : wWidth;
			SkScalar wCross = sColumn ? wWidth : wHeight;
			SkScalar wGap = wLine.m_Items.empty() ? 0 : sGap;
			tBool wOverflow = !wLine.m_Items.empty() && (wLine.m_Used + wGap + wMain > sMain);
			if (sWrap && wOverflow) {
				wFlush();
				wGap = 0;
			}
			wLine.m_Items.push_back({ wChild, wMain, wCross, wItemPos.m_FlexGrow, wItemPos.m_FlexShrink });
			wLine.m_Grow += wItemPos.m_FlexGrow;
			wLine.m_Used += wGap + wMain;
			if (wCross > wLine.m_Cross) wLine.m_Cross = wCross;
		}
		wFlush();
	}

	SkScalar tDelegatePos::FlexMinMain(tWidget* sWidget, tBool sColumn, SkScalar sMain, SkScalar sCross) {
		tBool wWidth = !sColumn;
		// A min-width or min-height of the widget or its rule is the floor. ClampAxis applies it.
		tUnitCss wMin = wWidth ? sWidget->m_MinWidth : sWidget->m_MinHeight;
		if (wMin.Empty() && (sWidget->m_DelegateCss.Format() != nullptr)) {
			wMin = wWidth ? sWidget->m_DelegateCss.Format()->MinWidth() : sWidget->m_DelegateCss.Format()->MinHeight();
		}
		SkScalar wFloor = sWidget->ClampAxis(0, sMain, wWidth);
		if (!wMin.Empty()) return wFloor;
		// No minimum written: an item does not shrink below its content, or below its
		// written size when that is smaller.
		SkScalar wContent = sColumn ? ContentHeight(sWidget, sCross) : ContentWidth(sWidget, sMain);
		SkScalar wSpecified = 0;
		if (DefiniteSize(sWidget, wWidth, sMain, wSpecified) && (wSpecified < wContent)) {
			wContent = wSpecified;
		}
		return SkMax(wFloor, wContent);
	}

	void tDelegatePos::ResolveFlexLine(tWidget* sParent, tFlexLine& sLine, tBool sColumn, SkScalar sGap, SkScalar sMain, SkScalar sCross) {
		tInt wCount = tInt(sLine.m_Items.size());
		// An unmeasured container (height 0 while a column is being sized) has no free space to share.
		if (wCount == 0 || sMain <= 0) return;
		SkScalar wGaps = sGap * SkScalar(wCount - 1);
		SkScalar wBaseSum = 0;
		for (auto& wItem : sLine.m_Items) wBaseSum += wItem.m_Main;
		SkScalar wInitialFree = sMain - wGaps - wBaseSum;
		if (wInitialFree > -0.01f && wInitialFree < 0.01f) return;
		tBool wGrowing = wInitialFree > 0;
		std::vector<SkScalar> wBase(wCount);
		std::vector<SkScalar> wFactor(wCount);
		std::vector<SkScalar> wSize(wCount);
		std::vector<SkScalar> wLow(wCount, 0);
		std::vector<SkScalar> wHigh(wCount, 0);
		std::vector<tBool> wFrozen(wCount, false);
		for (tInt wIndex = 0; wIndex < wCount; wIndex++) {
			tFlexPiece& wItem = sLine.m_Items[wIndex];
			wBase[wIndex] = wItem.m_Main;
			wSize[wIndex] = wItem.m_Main;
			// Shrink is weighted by the base size, so a big item gives up more.
			wFactor[wIndex] = wGrowing ? wItem.m_Grow : wItem.m_Shrink * wItem.m_Main;
			// Without a factor the item keeps its starting size.
			if (wFactor[wIndex] <= 0) {
				wFrozen[wIndex] = true;
				continue;
			}
			tWidget* wWidget = wItem.m_Widget;
			// A column item measures its height at its own width: that is its cross size.
			wLow[wIndex] = FlexMinMain(wWidget, sColumn, sMain, wItem.m_Cross);
			// ClampAxis lifts a size to the min and cuts it to the max: a huge size gives the max.
			wHigh[wIndex] = wWidget->ClampAxis(1.0e9f, sMain, !sColumn);
			if (wHigh[wIndex] < wLow[wIndex]) wHigh[wIndex] = wLow[wIndex];
		}
		// Each pass shares what is left among the items still free. An item pushed past its
		// min or max is frozen there and the others share again.
		for (tInt wPass = 0; wPass <= wCount; wPass++) {
			SkScalar wFactorSum = 0;
			SkScalar wTaken = wGaps;
			for (tInt wIndex = 0; wIndex < wCount; wIndex++) {
				if (wFrozen[wIndex]) {
					wTaken += wSize[wIndex];
				} else {
					wTaken += wBase[wIndex];
					wFactorSum += wFactor[wIndex];
				}
			}
			if (wFactorSum <= 0) break;
			SkScalar wRemaining = sMain - wTaken;
			// Growth factors below 1 in total only use that part of the free space.
			if (wGrowing && wFactorSum < 1) {
				SkScalar wPart = wInitialFree * wFactorSum;
				if (wPart < wRemaining) wRemaining = wPart;
			}
			SkScalar wViolation = 0;
			std::vector<SkScalar> wTarget(wCount, 0);
			std::vector<tBool> wMinHit(wCount, false);
			std::vector<tBool> wMaxHit(wCount, false);
			for (tInt wIndex = 0; wIndex < wCount; wIndex++) {
				if (wFrozen[wIndex]) continue;
				SkScalar wValue = wBase[wIndex] + wRemaining * wFactor[wIndex] / wFactorSum;
				SkScalar wClamped = wValue;
				if (wClamped < wLow[wIndex]) { wClamped = wLow[wIndex]; wMinHit[wIndex] = true; }
				if (wClamped > wHigh[wIndex]) { wClamped = wHigh[wIndex]; wMaxHit[wIndex] = true; }
				wViolation += wClamped - wValue;
				wTarget[wIndex] = wClamped;
			}
			tBool wDone = (wViolation > -0.01f) && (wViolation < 0.01f);
			for (tInt wIndex = 0; wIndex < wCount; wIndex++) {
				if (wFrozen[wIndex]) continue;
				wSize[wIndex] = wTarget[wIndex];
				// A total violation above 0 comes from minimums, below 0 from maximums.
				if (wDone || (wViolation > 0 && wMinHit[wIndex]) || (wViolation < 0 && wMaxHit[wIndex])) {
					wFrozen[wIndex] = true;
				}
			}
			if (wDone) break;
		}
		SkScalar wUsed = wGaps;
		SkScalar wLineCross = 0;
		for (tInt wIndex = 0; wIndex < wCount; wIndex++) {
			tFlexPiece& wItem = sLine.m_Items[wIndex];
			if (wSize[wIndex] < 0) wSize[wIndex] = 0;
			tBool wChanged = (wSize[wIndex] != wItem.m_Main);
			wItem.m_Main = wSize[wIndex];
			wUsed += wItem.m_Main;
			// A row item that got wider or narrower wraps its text differently: its height follows.
			if (wChanged && !sColumn) {
				SkScalar wDefinite = 0;
				if (!DefiniteSize(wItem.m_Widget, false, sCross, wDefinite)) {
					wItem.m_Cross = ContentHeight(wItem.m_Widget, wItem.m_Main);
				}
			}
			if (wItem.m_Cross > wLineCross) wLineCross = wItem.m_Cross;
		}
		sLine.m_Used = wUsed;
		sLine.m_Cross = wLineCross;
	}

	SkScalar tDelegatePos::FlexCrossSize(tWidget* sParent, SkScalar sMain) {
		if (!m_FlexWrap || m_FlexDirection == tFlexDirection::Column) return 0;
		std::vector<tFlexLine> wLines;
		SkScalar wLineGap = RowGapPixels(sParent);
		SkScalar wColumnGap = ColumnGapPixels(sParent);
		PackFlexLines(sParent, false, true, wColumnGap, sMain, 0, wLines);
		SkScalar wTotal = 0;
		for (tSize wIndex = 0; wIndex < wLines.size(); wIndex++) {
			// Grow and shrink change the item widths, and so the height of wrapped text.
			ResolveFlexLine(sParent, wLines[wIndex], false, wColumnGap, sMain, 0);
			if (wIndex > 0) wTotal += wLineGap;
			wTotal += wLines[wIndex].m_Cross;
		}
		return wTotal;
	}

	void tDelegatePos::LayoutBlock(tWidget* sParent) {
		tWidget::tVectorWidget wChildren = sParent->m_ChildrenVector;
		sParent->RenumOrder(wChildren);
		SkScalar wGap = RowGapPixels(sParent);
		SkScalar wInnerW = m_Rect.width();
		SkScalar wInnerH = m_Rect.height();
		SkScalar wY = m_Rect.fTop;
		tBool wFirst = true;
		for (auto wChild : wChildren) {
			if (!wChild->InFlow()) continue;
			// A panel with children fills the row. A label has no children: width auto hugs the text.
			SkScalar wWidth = 0;
			SkScalar wHeight = 0;
			if (!DefiniteSize(wChild, true, wInnerW, wWidth)) {
				if (wChild->m_ChildrenVector.empty()) {
					wWidth = ContentWidth(wChild, wInnerW);
				} else {
					wWidth = FlowSize(wChild, wChild->m_UnitWidth, wInnerW, wInnerW, true);
				}
			}
			if (!DefiniteSize(wChild, false, wInnerH, wHeight)) {
				wHeight = ContentHeight(wChild, wWidth);
			}
			if (!wFirst) wY += wGap;
			wFirst = false;
			Place(wChild, m_Rect.fLeft, wY, wWidth, wHeight);
			wY += wHeight;
		}
	}

	void tDelegatePos::LayoutInline(tWidget* sParent, tBool sKeepHeight) {
		tWidget::tVectorWidget wChildren = sParent->m_ChildrenVector;
		sParent->RenumOrder(wChildren);
		SkScalar wGap = ColumnGapPixels(sParent);
		SkScalar wLineGap = RowGapPixels(sParent);
		SkScalar wInnerW = m_Rect.width();
		SkScalar wInnerH = m_Rect.height();
		struct tFlowItem {
			tWidget* m_Widget;
			SkScalar m_X;
			SkScalar m_Width;
			SkScalar m_Height;
		};
		std::vector<tFlowItem> wLine;
		SkScalar wX = m_Rect.fLeft;
		SkScalar wY = m_Rect.fTop;
		SkScalar wLineH = 0;
		auto wFlush = [&]() {
			if (wLine.empty()) return;
			for (auto wItem : wLine) {
				SkScalar wHeight = sKeepHeight ? wItem.m_Height : wLineH;
				Place(wItem.m_Widget, wItem.m_X, wY, wItem.m_Width, wHeight);
			}
			wY += wLineH + wLineGap;
			wX = m_Rect.fLeft;
			wLineH = 0;
			wLine.clear();
		};
		for (auto wChild : wChildren) {
			if (!wChild->InFlow()) continue;
			// Inline and inline-block shrink to their content when neither XML nor CSS gives a length.
			SkScalar wWidth = 0;
			SkScalar wHeight = 0;
			if (!DefiniteSize(wChild, true, wInnerW, wWidth)) {
				wWidth = ContentWidth(wChild, wInnerW);
			}
			if (!DefiniteSize(wChild, false, wInnerH, wHeight)) {
				wHeight = ContentHeight(wChild, wWidth);
			}
			// An item that does not fit starts the next line, as in a browser. An item wider
			// than the whole line stays alone on its line.
			if (!wLine.empty() && wX + wWidth > m_Rect.fLeft + wInnerW + 0.01f) {
				wFlush();
			}
			wLine.push_back({ wChild, wX, wWidth, wHeight });
			if (wHeight > wLineH) wLineH = wHeight;
			wX += wWidth + wGap;
		}
		wFlush();
	}

	void tDelegatePos::LayoutFlex(tWidget* sParent) {
		tBool wColumn = m_FlexDirection == tFlexDirection::Column;
		// Main-axis gap between items, cross-axis gap between wrapped lines.
		SkScalar wGap = wColumn ? RowGapPixels(sParent) : ColumnGapPixels(sParent);
		SkScalar wLineGap = wColumn ? ColumnGapPixels(sParent) : RowGapPixels(sParent);
		SkScalar wMain = wColumn ? m_Rect.height() : m_Rect.width();
		SkScalar wCross = wColumn ? m_Rect.width() : m_Rect.height();
		// A column is measured with a height of 0. Wrapping against that size puts
		// every item on its own line, and those lines run across, like a row.
		// An indefinite main size stays one line, so the container can grow around it.
		tBool wWrap = m_FlexWrap && (wMain > 0);
		std::vector<tFlexLine> wLines;
		PackFlexLines(sParent, wColumn, wWrap, wGap, wMain, wCross, wLines);
		SkScalar wOrigin = wColumn ? m_Rect.fTop : m_Rect.fLeft;
		SkScalar wCrossPos = wColumn ? m_Rect.fLeft : m_Rect.fTop;
		for (auto& wLine : wLines) {
			// Growing items take the free space, shrinking ones give up the overflow. What is
			// left (items at their max) goes to justify-content.
			ResolveFlexLine(sParent, wLine, wColumn, wGap, wMain, wCross);
			SkScalar wFree = wMain - wLine.m_Used;
			if (wFree < 0) wFree = 0;
			tInt wCount = tInt(wLine.m_Items.size());
			SkScalar wLeading = 0;
			SkScalar wBetween = wGap;
			if (wFree > 0 && wCount > 0) {
				switch (m_JustifyContent) {
				case tJustifyContent::End:
					wLeading = wFree;
					break;
				case tJustifyContent::Center:
					wLeading = wFree / 2;
					break;
				case tJustifyContent::SpaceBetween:
					if (wCount > 1) wBetween = wGap + wFree / SkScalar(wCount - 1);
					break;
				case tJustifyContent::SpaceAround: {
					SkScalar wSlot = wFree / SkScalar(wCount);
					wLeading = wSlot / 2;
					wBetween = wGap + wSlot;
					break;
				}
				case tJustifyContent::SpaceEvenly: {
					SkScalar wSlot = wFree / SkScalar(wCount + 1);
					wLeading = wSlot;
					wBetween = wGap + wSlot;
					break;
				}
				default:
					break;
				}
			}
			SkScalar wCursor = wOrigin + wLeading;
			// One line still fills the free cross axis. Extra lines use the item size.
			SkScalar wLineCross = (wLines.size() == 1 && wCross > wLine.m_Cross) ? wCross : wLine.m_Cross;
			for (auto& wItem : wLine.m_Items) {
				SkScalar wMainSize = wItem.m_Main;
				SkScalar wCrossDefinite = 0;
				tBool wHasCross = DefiniteSize(wItem.m_Widget, wColumn, wCross, wCrossDefinite);
				tBool wStretch = m_AlignItems == tAlignItems::Stretch && !wHasCross;
				SkScalar wCrossSize = wStretch ? wLineCross : wItem.m_Cross;
				wCrossSize = wItem.m_Widget->ClampAxis(wCrossSize, wCross, wColumn);
				SkScalar wOffset = 0;
				if (m_AlignItems == tAlignItems::Center) {
					wOffset = (wLineCross - wCrossSize) / 2;
				} else if (m_AlignItems == tAlignItems::End) {
					wOffset = wLineCross - wCrossSize;
				}
				if (wOffset < 0) wOffset = 0;
				if (wColumn) {
					Place(wItem.m_Widget, wCrossPos + wOffset, wCursor, wCrossSize, wMainSize);
				} else {
					Place(wItem.m_Widget, wCursor, wCrossPos + wOffset, wMainSize, wCrossSize);
				}
				wCursor += wMainSize + wBetween;
			}
			wCrossPos += wLine.m_Cross + wLineGap;
		}
	}

	// Grid ===================================================================

	void tDelegatePos::PlaceGridItems(tWidget* sParent, std::vector<tGridItem>& sItems, tInt& sColumns, tInt& sRows) {
		tWidget::tVectorWidget wChildren = sParent->m_ChildrenVector;
		sParent->RenumOrder(wChildren);
		sColumns = SkMax(tInt(m_GridColumns.size()), 1);
		sRows = 0;
		// A negative end line counts from the last line of the template: -1 is
		// the line after the last explicit track.
		tInt wTemplateColumns = sColumns;
		tInt wTemplateRows = SkMax(tInt(m_GridRows.size()), 1);
		auto wSpanOf = [](tInt sStart, tInt sSpan, tInt sEnd, tInt sTracks) -> tInt {
			if (sEnd >= 0 || sStart <= 0) return sSpan;
			tInt wEnd = sTracks + 2 + sEnd;
			return (wEnd > sStart) ? wEnd - sStart : 1;
		};
		// Explicit lines past the template add implicit columns.
		for (auto wChild : wChildren) {
			if (!wChild->InFlow()) continue;
			tDelegatePos& wPos = wChild->m_DelegatePos;
			if (wPos.m_GridColumn > 0) {
				tInt wSpan = wSpanOf(wPos.m_GridColumn, wPos.m_GridColumnSpan, wPos.m_GridColumnEnd, wTemplateColumns);
				sColumns = SkMax(sColumns, wPos.m_GridColumn + wSpan - 1);
			}
		}
		// Occupancy, grown row by row. Index is (row - 1) * columns + (column - 1).
		std::vector<tBool> wTaken;
		auto wReserve = [&](tInt sRow) {
			while (tInt(wTaken.size()) < sRow * sColumns) wTaken.push_back(false);
			if (sRow > sRows) sRows = sRow;
		};
		auto wFree = [&](tInt sColumn, tInt sRow, tInt sColumnSpan, tInt sRowSpan) -> tBool {
			wReserve(sRow + sRowSpan - 1);
			for (tInt wRow = sRow; wRow < sRow + sRowSpan; wRow++) {
				for (tInt wColumn = sColumn; wColumn < sColumn + sColumnSpan; wColumn++) {
					if (wTaken[(wRow - 1) * sColumns + (wColumn - 1)]) return false;
				}
			}
			return true;
		};
		auto wMark = [&](tGridItem& sItem) {
			wReserve(sItem.m_Row + sItem.m_RowSpan - 1);
			for (tInt wRow = sItem.m_Row; wRow < sItem.m_Row + sItem.m_RowSpan; wRow++) {
				for (tInt wColumn = sItem.m_Column; wColumn < sItem.m_Column + sItem.m_ColumnSpan; wColumn++) {
					wTaken[(wRow - 1) * sColumns + (wColumn - 1)] = true;
				}
			}
		};
		// Pass 1: both lines written.
		std::vector<tGridItem> wAuto;
		for (auto wChild : wChildren) {
			if (!wChild->InFlow()) continue;
			tDelegatePos& wPos = wChild->m_DelegatePos;
			tInt wColumnSpan = wSpanOf(wPos.m_GridColumn, wPos.m_GridColumnSpan, wPos.m_GridColumnEnd, wTemplateColumns);
			tInt wRowSpan = wSpanOf(wPos.m_GridRow, wPos.m_GridRowSpan, wPos.m_GridRowEnd, wTemplateRows);
			tGridItem wItem = { wChild, wPos.m_GridColumn, SkMin(wColumnSpan, sColumns), wPos.m_GridRow, wRowSpan, 0 };
			if (wItem.m_Column > 0 && wItem.m_Row > 0) {
				wMark(wItem);
				sItems.push_back(wItem);
			} else {
				wAuto.push_back(wItem);
			}
		}
		// Pass 2: the others, from a cursor that only moves forward.
		tInt wCursorColumn = 1;
		tInt wCursorRow = 1;
		for (auto& wItem : wAuto) {
			if (wItem.m_Column > 0) {
				// Fixed column: the first row where its cells are free.
				tInt wRow = (wItem.m_Column < wCursorColumn) ? wCursorRow + 1 : wCursorRow;
				while (!wFree(wItem.m_Column, wRow, wItem.m_ColumnSpan, wItem.m_RowSpan)) wRow++;
				wItem.m_Row = wRow;
			} else if (wItem.m_Row > 0) {
				// Fixed row: the first free column of that row.
				tInt wColumn = 1;
				while (wColumn + wItem.m_ColumnSpan - 1 <= sColumns && !wFree(wColumn, wItem.m_Row, wItem.m_ColumnSpan, wItem.m_RowSpan)) wColumn++;
				if (wColumn + wItem.m_ColumnSpan - 1 > sColumns) wColumn = 1;
				wItem.m_Column = wColumn;
			} else {
				tInt wColumn = wCursorColumn;
				tInt wRow = wCursorRow;
				while (true) {
					if (wColumn + wItem.m_ColumnSpan - 1 > sColumns) {
						wColumn = 1;
						wRow++;
						continue;
					}
					if (wFree(wColumn, wRow, wItem.m_ColumnSpan, wItem.m_RowSpan)) break;
					wColumn++;
				}
				wItem.m_Column = wColumn;
				wItem.m_Row = wRow;
			}
			wMark(wItem);
			sItems.push_back(wItem);
			wCursorColumn = wItem.m_Column + wItem.m_ColumnSpan;
			wCursorRow = wItem.m_Row;
			if (wCursorColumn > sColumns) {
				wCursorColumn = 1;
				wCursorRow++;
			}
		}
		if (sRows < tInt(m_GridRows.size())) sRows = tInt(m_GridRows.size());
	}

	void tDelegatePos::SizeGridTracks(tWidget* sParent, const tGridTracks& sTracks, std::vector<tGridItem>& sItems, tBool sColumns, tInt sCount, SkScalar sAvailable, tBool sIntrinsic, tBool sStretchAuto, std::vector<SkScalar>& sSizes) {
		sSizes.assign(sCount, 0);
		// Per track: the content is measured, the fr share, the growth limit of a fixed maximum.
		std::vector<tBool> wContent(sCount, false);
		std::vector<tBool> wAutoMax(sCount, false);
		std::vector<SkScalar> wFr(sCount, 0);
		std::vector<SkScalar> wLimit(sCount, -1);
		const tGridTrack wAutoTrack = { tGridTrack::tKind::Auto, tUnitCss(), 0, false, tGridTrack::tKind::Auto, tUnitCss() };
		for (tInt wIndex = 0; wIndex < sCount; wIndex++) {
			const tGridTrack& wTrack = (wIndex < tInt(sTracks.size())) ? sTracks[wIndex] : wAutoTrack;
			switch (wTrack.m_Kind) {
			case tGridTrack::tKind::Fixed:
				sSizes[wIndex] = ExplicitOrStretch(wTrack.m_Size, sParent->Zoom(), sAvailable, 0);
				break;
			case tGridTrack::tKind::Fr:
				if (sIntrinsic) {
					wContent[wIndex] = true;
					wAutoMax[wIndex] = true;
				} else {
					wFr[wIndex] = wTrack.m_Fr;
				}
				break;
			case tGridTrack::tKind::MinMax:
				if (wTrack.m_MinAuto) {
					wContent[wIndex] = true;
				} else {
					sSizes[wIndex] = ExplicitOrStretch(wTrack.m_Size, sParent->Zoom(), sAvailable, 0);
				}
				switch (wTrack.m_MaxKind) {
				case tGridTrack::tKind::Fixed:
					wLimit[wIndex] = ExplicitOrStretch(wTrack.m_MaxSize, sParent->Zoom(), sAvailable, 0);
					if (wLimit[wIndex] < sSizes[wIndex]) wLimit[wIndex] = sSizes[wIndex];
					break;
				case tGridTrack::tKind::Fr:
					if (sIntrinsic) {
						wContent[wIndex] = true;
						wAutoMax[wIndex] = true;
					} else {
						wFr[wIndex] = wTrack.m_Fr;
					}
					break;
				default:
					// minmax(x, auto): at least x, grows with the content and the free space.
					wContent[wIndex] = true;
					wAutoMax[wIndex] = true;
					break;
				}
				break;
			default:
				wContent[wIndex] = true;
				wAutoMax[wIndex] = true;
				break;
			}
		}
		// Content: the largest item that sits in that track alone.
		for (auto& wItem : sItems) {
			tInt wLine = sColumns ? wItem.m_Column : wItem.m_Row;
			tInt wSpan = sColumns ? wItem.m_ColumnSpan : wItem.m_RowSpan;
			if (wSpan != 1 || !wContent[wLine - 1]) continue;
			SkScalar wSize = 0;
			if (sColumns) {
				if (!DefiniteSize(wItem.m_Widget, true, sAvailable, wSize)) {
					wSize = ContentWidth(wItem.m_Widget, sAvailable);
				}
			} else {
				if (!DefiniteSize(wItem.m_Widget, false, sAvailable, wSize)) {
					wSize = ContentHeight(wItem.m_Widget, wItem.m_Width);
				}
			}
			// A fixed maximum caps the content of minmax(auto, x).
			if (wLimit[wLine - 1] >= 0 && wSize > wLimit[wLine - 1]) wSize = wLimit[wLine - 1];
			if (wSize > sSizes[wLine - 1]) sSizes[wLine - 1] = wSize;
		}
		if (sIntrinsic) return;
		SkScalar wUsed = 0;
		SkScalar wFrTotal = 0;
		for (tInt wIndex = 0; wIndex < sCount; wIndex++) {
			if (wFr[wIndex] > 0) wFrTotal += wFr[wIndex];
			else wUsed += sSizes[wIndex];
		}
		SkScalar wFree = sAvailable - wUsed;
		if (wFree <= 0) return;
		// Fixed maximums: the free space is shared until each one is reached.
		while (wFree > 0) {
			tInt wGrowing = 0;
			for (tInt wIndex = 0; wIndex < sCount; wIndex++) {
				if (wLimit[wIndex] > sSizes[wIndex]) wGrowing++;
			}
			if (wGrowing == 0) break;
			SkScalar wShare = wFree / SkScalar(wGrowing);
			SkScalar wTaken = 0;
			for (tInt wIndex = 0; wIndex < sCount; wIndex++) {
				if (wLimit[wIndex] <= sSizes[wIndex]) continue;
				SkScalar wGrow = SkMin(wShare, wLimit[wIndex] - sSizes[wIndex]);
				sSizes[wIndex] += wGrow;
				wTaken += wGrow;
			}
			wFree -= wTaken;
			if (wTaken <= 0) break;
		}
		if (wFrTotal > 0) {
			// Fr tracks share the rest. A minmax(x, 1fr) share below x is frozen at x.
			std::vector<tBool> wFrozen(sCount, false);
			while (true) {
				SkScalar wPool = wFree;
				SkScalar wTotal = 0;
				for (tInt wIndex = 0; wIndex < sCount; wIndex++) {
					if (wFr[wIndex] > 0 && !wFrozen[wIndex]) wTotal += wFr[wIndex];
				}
				if (wTotal <= 0) break;
				tBool wStable = true;
				for (tInt wIndex = 0; wIndex < sCount; wIndex++) {
					if (wFr[wIndex] <= 0 || wFrozen[wIndex]) continue;
					SkScalar wShare = wPool * wFr[wIndex] / wTotal;
					if (wShare < sSizes[wIndex]) {
						wFrozen[wIndex] = true;
						wFree -= sSizes[wIndex];
						if (wFree < 0) wFree = 0;
						wStable = false;
						break;
					}
				}
				if (!wStable) continue;
				for (tInt wIndex = 0; wIndex < sCount; wIndex++) {
					if (wFr[wIndex] > 0 && !wFrozen[wIndex]) sSizes[wIndex] = wPool * wFr[wIndex] / wTotal;
				}
				break;
			}
		} else if (sStretchAuto) {
			// No fr: the auto tracks share the free space, as CSS does.
			tInt wAutoCount = 0;
			for (tInt wIndex = 0; wIndex < sCount; wIndex++) {
				if (wAutoMax[wIndex]) wAutoCount++;
			}
			if (wAutoCount > 0) {
				SkScalar wShare = wFree / SkScalar(wAutoCount);
				for (tInt wIndex = 0; wIndex < sCount; wIndex++) {
					if (wAutoMax[wIndex]) sSizes[wIndex] += wShare;
				}
			}
		}
	}

	void tDelegatePos::SizeGridColumns(tWidget* sParent, std::vector<tGridItem>& sItems, tInt sColumns, SkScalar sWidth, SkScalar sGap, tBool sIntrinsic, std::vector<SkScalar>& sSizes) {
		SkScalar wAvailable = sWidth - sGap * SkScalar(sColumns - 1);
		if (wAvailable < 0) wAvailable = 0;
		tBool wStretch = !sIntrinsic && (m_JustifyContent == tJustifyContent::Start);
		SizeGridTracks(sParent, m_GridColumns, sItems, true, sColumns, wAvailable, sIntrinsic, wStretch, sSizes);
	}

	SkScalar tDelegatePos::GridItemWidth(tGridItem& sItem, SkScalar sCell) {
		SkScalar wWidth = 0;
		if (!DefiniteSize(sItem.m_Widget, true, sCell, wWidth)) {
			if (m_JustifyItems == tAlignItems::Stretch) {
				wWidth = sCell;
			} else {
				wWidth = ContentWidth(sItem.m_Widget, sCell);
			}
		}
		wWidth = sItem.m_Widget->ClampAxis(wWidth, sCell, true);
		if (wWidth > sCell) wWidth = sCell;
		return wWidth;
	}

	void tDelegatePos::SizeGridRows(tWidget* sParent, std::vector<tGridItem>& sItems, tInt sRows, SkScalar sHeight, SkScalar sRowGap, SkScalar sColumnGap, const std::vector<SkScalar>& sColumns, std::vector<SkScalar>& sSizes) {
		// Each item knows its width now: the cell, less when definite or hugging.
		for (auto& wItem : sItems) {
			SkScalar wCell = 0;
			for (tInt wColumn = wItem.m_Column; wColumn < wItem.m_Column + wItem.m_ColumnSpan; wColumn++) {
				if (wColumn > wItem.m_Column) wCell += sColumnGap;
				wCell += sColumns[wColumn - 1];
			}
			wItem.m_Width = GridItemWidth(wItem, wCell);
		}
		// Measured without a height: an fr row has nothing to share, so it hugs its content.
		tBool wIntrinsic = sHeight <= 0;
		SkScalar wAvailable = sHeight - sRowGap * SkScalar(sRows - 1);
		if (wAvailable < 0) wAvailable = 0;
		tBool wStretch = m_AlignContent == tAlignItems::Stretch;
		SizeGridTracks(sParent, m_GridRows, sItems, false, sRows, wAvailable, wIntrinsic, wStretch, sSizes);
	}

	SkScalar tDelegatePos::GridIntrinsicWidth(tWidget* sParent, SkScalar sAvailable) {
		std::vector<tGridItem> wItems;
		tInt wColumnCount = 0;
		tInt wRowCount = 0;
		PlaceGridItems(sParent, wItems, wColumnCount, wRowCount);
		if (wItems.empty()) return 0;
		SkScalar wGap = ColumnGapPixels(sParent);
		std::vector<SkScalar> wColumns;
		SizeGridColumns(sParent, wItems, wColumnCount, sAvailable > 0 ? sAvailable : 0, wGap, true, wColumns);
		SkScalar wWidth = wGap * SkScalar(wColumnCount - 1);
		for (auto wSize : wColumns) wWidth += wSize;
		return wWidth;
	}

	void tDelegatePos::LayoutGrid(tWidget* sParent) {
		std::vector<tGridItem> wItems;
		tInt wColumnCount = 0;
		tInt wRowCount = 0;
		PlaceGridItems(sParent, wItems, wColumnCount, wRowCount);
		if (wItems.empty()) return;
		SkScalar wColumnGap = ColumnGapPixels(sParent);
		SkScalar wRowGap = RowGapPixels(sParent);
		std::vector<SkScalar> wColumns;
		std::vector<SkScalar> wRows;
		SizeGridColumns(sParent, wItems, wColumnCount, m_Rect.width(), wColumnGap, false, wColumns);
		SizeGridRows(sParent, wItems, wRowCount, m_Rect.height(), wRowGap, wColumnGap, wColumns, wRows);
		// Line positions. Edge n is the start of track n, the last one is the end.
		std::vector<SkScalar> wLeft(wColumnCount + 1, 0);
		std::vector<SkScalar> wTop(wRowCount + 1, 0);
		for (tInt wIndex = 0; wIndex < wColumnCount; wIndex++) wLeft[wIndex + 1] = wLeft[wIndex] + wColumns[wIndex] + wColumnGap;
		for (tInt wIndex = 0; wIndex < wRowCount; wIndex++) wTop[wIndex + 1] = wTop[wIndex] + wRows[wIndex] + wRowGap;
		SkScalar wTotalW = wLeft[wColumnCount] - wColumnGap;
		SkScalar wTotalH = wTop[wRowCount] - wRowGap;
		// Free space left by fixed tracks: justify-content and align-content move the whole grid.
		SkScalar wOffsetX = 0;
		SkScalar wFreeW = m_Rect.width() - wTotalW;
		if (wFreeW > 0) {
			if (m_JustifyContent == tJustifyContent::Center) wOffsetX = wFreeW / 2;
			else if (m_JustifyContent == tJustifyContent::End) wOffsetX = wFreeW;
		}
		SkScalar wOffsetY = 0;
		SkScalar wFreeH = m_Rect.height() - wTotalH;
		if (wFreeH > 0) {
			if (m_AlignContent == tAlignItems::Center) wOffsetY = wFreeH / 2;
			else if (m_AlignContent == tAlignItems::End) wOffsetY = wFreeH;
		}
		for (auto& wItem : wItems) {
			SkScalar wCellX = m_Rect.fLeft + wOffsetX + wLeft[wItem.m_Column - 1];
			SkScalar wCellY = m_Rect.fTop + wOffsetY + wTop[wItem.m_Row - 1];
			SkScalar wCellW = wLeft[wItem.m_Column + wItem.m_ColumnSpan - 1] - wLeft[wItem.m_Column - 1] - wColumnGap;
			SkScalar wCellH = wTop[wItem.m_Row + wItem.m_RowSpan - 1] - wTop[wItem.m_Row - 1] - wRowGap;
			SkScalar wWidth = wItem.m_Width;
			SkScalar wHeight = 0;
			if (!DefiniteSize(wItem.m_Widget, false, wCellH, wHeight)) {
				wHeight = (m_AlignItems == tAlignItems::Stretch) ? wCellH : ContentHeight(wItem.m_Widget, wWidth);
			}
			wHeight = wItem.m_Widget->ClampAxis(wHeight, wCellH, false);
			if (wHeight > wCellH) wHeight = wCellH;
			SkScalar wDeltaX = 0;
			if (m_JustifyItems == tAlignItems::Center) wDeltaX = (wCellW - wWidth) / 2;
			else if (m_JustifyItems == tAlignItems::End) wDeltaX = wCellW - wWidth;
			SkScalar wDeltaY = 0;
			if (m_AlignItems == tAlignItems::Center) wDeltaY = (wCellH - wHeight) / 2;
			else if (m_AlignItems == tAlignItems::End) wDeltaY = wCellH - wHeight;
			if (wDeltaX < 0) wDeltaX = 0;
			if (wDeltaY < 0) wDeltaY = 0;
			Place(wItem.m_Widget, wCellX + wDeltaX, wCellY + wDeltaY, wWidth, wHeight);
		}
	}

	void tDelegatePos::PlacePositioned(tWidget* sParent) {
		tWidget* wView = sParent;
		while (wView->m_Parent != nullptr) wView = wView->m_Parent;
		for (auto wChild : sParent->m_ChildrenVector) {
			if (!wChild->Visible()) continue;
			tPositionCss wPosition = wChild->m_DelegatePos.m_PositionCss;
			if (wPosition != tPositionCss::Absolute && wPosition != tPositionCss::Fixed) continue;
			tBool wFixed = (wPosition == tPositionCss::Fixed);
			SkScalar wRefW = wFixed ? wView->Width() : m_Rect.width();
			SkScalar wRefH = wFixed ? wView->Height() : m_Rect.height();
			EnsureFormat(wChild);
			SkScalar wWidth = wChild->Width();
			SkScalar wHeight = wChild->Height();
			SkScalar wSize = 0;
			tBool wWidthSet = DefiniteSize(wChild, true, wRefW, wSize);
			if (wWidthSet) wWidth = wSize;
			tBool wHeightSet = DefiniteSize(wChild, false, wRefH, wSize);
			if (wHeightSet) wHeight = wSize;
			// absolute counts from the parent's padding box. fixed counts from the window.
			SkScalar wX = m_Rect.fLeft;
			SkScalar wY = m_Rect.fTop;
			if (wFixed) {
				SkPoint wOrigin;
				sParent->PointChildToGlobal(0, 0, wOrigin);
				wX = -wOrigin.fX;
				wY = -wOrigin.fY;
			}
			ApplyInset(wChild, false, wRefW, wChild->m_UnitX, wChild->m_UnitRight, wX, wWidth, wWidthSet);
			ApplyInset(wChild, true, wRefH, wChild->m_UnitY, wChild->m_UnitBottom, wY, wHeight, wHeightSet);
			wChild->Fixed(wFixed);
			Place(wChild, wX, wY, wWidth, wHeight);
		}
	}

	void tDelegatePos::SetChildrenPosAndRect(tWidget* sParent) {
#ifdef DebugPos
		if (!sParent->m_ChildrenVector.empty()) cout << "SetChildren :" << sParent->Id() << endl; 
#endif
		// The child rule is read here: the first layout runs before the child's ApplyFormat.
		for (auto wChild : sParent->m_ChildrenVector) {
			EnsureFormat(wChild);
			tPositionCss wPosition = wChild->m_DelegatePos.m_PositionCss;
			if (wPosition == tPositionCss::Fixed) wChild->Fixed(true);
			else if (wPosition != tPositionCss::NotSet) wChild->Fixed(false);
		}
		if (m_Layout == tLayout::Grid) {
			LayoutGrid(sParent);
			PlacePositioned(sParent);
			return;
		}
		if (m_Layout == tLayout::Block) {
			LayoutBlock(sParent);
			PlacePositioned(sParent);
			return;
		}
		if (m_Layout == tLayout::Inline) {
			LayoutInline(sParent, false);
			PlacePositioned(sParent);
			return;
		}
		if (m_Layout == tLayout::InlineBlock) {
			LayoutInline(sParent, true);
			PlacePositioned(sParent);
			return;
		}
		if (m_Layout == tLayout::Flex) {
			LayoutFlex(sParent);
			PlacePositioned(sParent);
			return;
		}
		tWidget::tVectorWidget wWidgetClient;

		tWidget::tVectorWidget wChildren= sParent->m_ChildrenVector;
		sParent->RenumOrder(wChildren);

		tWidget::tVectorWidget wFill;
		for (auto wWidget : wChildren) {
				// Hidden children stay out of the dock, so a menu bar hidden on
				// macOS does not keep its band above the navigation bar.
				if (!wWidget->Visible()) continue;
				// A fixed child is placed by its owner, not by the dock layout.
				// CSS absolute and fixed are placed after the flow, at x and y.
				if (wWidget->m_Fixed) continue;
				tPositionCss wPosition = wWidget->m_DelegatePos.m_PositionCss;
				if (wPosition == tPositionCss::Absolute || wPosition == tPositionCss::Fixed) continue;
				tDisplay wDisplay = wWidget->m_DelegatePos.m_Display;
				if ((wDisplay == tDisplay::Client) || (wDisplay == tDisplay::Center)){
					wWidgetClient.push_back(wWidget);
				} else if ((wDisplay == tDisplay::Top || wDisplay == tDisplay::Bottom) &&
						   wWidget->m_UnitHeight.Unit() == tUnitMetrics::percent) {
					// Place fixed bands first so a 100% height gets the remainder.
					wFill.push_back(wWidget);
				} else {
					WidgetPosAndRect(wWidget);
				}
		}
		for (auto wWidget : wFill) {
			WidgetPosAndRect(wWidget);
		}
		// After Client
		for (auto wWidget : wWidgetClient) {
			WidgetPosAndRect(wWidget);
		}
		PlacePositioned(sParent);
	}

}; // end of Namespace SkUI
