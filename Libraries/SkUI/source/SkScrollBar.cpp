//=============================================================================
// SkScrollBox Element Scroll Box
/**
 * @page SkScrollBoc
 * @par
 * @par SkScrollBox defines the system for elevator
 */
 //! Class ancestor of all classes
//=============================================================================

#include "../include/SkScrollBar.hpp"
#include "../include/SkWindow.hpp"

namespace SkUI {

	void Inset(SkRect& sRect, SkScalar sValue) {
		sRect.fLeft = sRect.fLeft + sValue;
		sRect.fRight = sRect.fRight - sValue;
		sRect.fTop = sRect.fTop + sValue;
		sRect.fBottom = sRect.fBottom - sValue;
	}

	tScrollBar::tScrollBar() :
		tWidget(),
		m_Receptor(nullptr),
		m_Total(100),
		m_Page(10),
		m_Step(1),
		m_StepScroll(0),
		m_Delay(0),
		m_TrackRefPosition(0),
		m_Position(0),
		m_RectThumb(),
		m_RectMinThumb(),
		m_RectTrack(),
		m_RectArrowTop(),
		m_RectArrowBottom(),
		m_DelegateScrollBar(),
		m_DelegateThumb(),
		m_IsArrow(false),
		m_Type(tScrollBarType::tNothing),
		m_PixelDiffThumb(0),
		m_Clicked(false) {}

	tScrollBar::tScrollBar(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) : 
		tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable),
		m_Receptor(nullptr), 
		m_Total(100),
		m_Page(20),
		m_Step(5),
		m_StepScroll(0),
		m_Delay(0),
		m_TrackRefPosition(0),
		m_Position(0),
		m_RectThumb(),
		m_RectMinThumb(),
		m_RectTrack(),
		m_RectArrowTop(),
		m_RectArrowBottom(),
		m_DelegateScrollBar(),
		m_DelegateThumb(),
		m_IsArrow(true),
		m_Type(tScrollBarType::tNothing),
		m_PixelDiffThumb(0),
		m_Clicked(false) {}

	tScrollBar::~tScrollBar() {}

	void tScrollBar::GetTopArrowRect(SkRect& sRect) {
		sRect.fBottom = sRect.fTop + sRect.width();
	}
	void tScrollBar::GetBottomArrowRect(SkRect& sRect) {
		sRect.fTop = sRect.fBottom - sRect.width();
	}

	void tScrollBar::GetLeftArrowRect(SkRect& sRect) {
		sRect.fRight = sRect.fLeft + sRect.height();
	}
	void tScrollBar::GetRightArrowRect(SkRect& sRect) {
		sRect.fLeft = sRect.fRight - sRect.height();
	}

	SkScalar tScrollBar::PixelTrack() {
		switch (Display()) {
		// Horizontal
		case tDisplay::Top :
		case tDisplay::Bottom: {
			SkScalar wPixelTrack = LocalBounds().width();
			if (m_IsArrow) {
				wPixelTrack -= LocalBounds().height() * 2;
			}
			return(wPixelTrack);
		}
		// Vertical
		case tDisplay::Left:
		case tDisplay::Right: {
			SkScalar wPixelTrack = LocalBounds().height();
			if (m_IsArrow) {
				wPixelTrack -= LocalBounds().width() * 2;
			}
			return(wPixelTrack);
		}
		default: {}
		}
		return(0);
	}


	void tScrollBar::SetStaticRect() {
		SkRect wClientRect = LocalBounds();
		// Arrow ==============================================================
		if (m_IsArrow) {
			switch (Display()) {
			// Horizontal
			case tDisplay::Top:
			case tDisplay::Bottom: {
				m_RectArrowTop = wClientRect;
				m_RectArrowTop.fRight = wClientRect.height();

				m_RectArrowBottom = wClientRect;
				m_RectArrowBottom.fLeft = m_RectArrowBottom.fRight - wClientRect.height();

				wClientRect.fLeft = wClientRect.height();
				wClientRect.fRight = wClientRect.fRight - wClientRect.height();
				break;
			}
			// Vertical
			case tDisplay::Left:
			case tDisplay::Right: {
				m_RectArrowTop = wClientRect;
				m_RectArrowTop.fBottom = wClientRect.width();

				m_RectArrowBottom = wClientRect;
				m_RectArrowBottom.fTop = m_RectArrowBottom.fBottom - wClientRect.width();

				wClientRect.fTop = wClientRect.width();
				wClientRect.fBottom = wClientRect.fBottom - wClientRect.width();
				break;
			}
			default: {}
			}
		}
		m_RectTrack = wClientRect;
	}

	void tScrollBar::SetRectThumb() {
		m_RectThumb = m_RectTrack;

		switch (Display()) {
		// Horizontal
		case tDisplay::Top:
		case tDisplay::Bottom: {
			m_RectThumb.fLeft = m_RectTrack.fLeft + RefToPixel(m_Position);
			m_RectThumb.fRight = m_RectThumb.fLeft + RefToPixel(m_Page);

			m_RectMinThumb = m_RectThumb;
			if (m_RectMinThumb.width() < Cst_MinSize) {
				m_RectMinThumb.fRight = m_RectThumb.fLeft + Cst_MinSize;
				if (m_RectMinThumb.fRight > m_RectTrack.fRight) {
					m_RectMinThumb.fRight = m_RectTrack.fRight;
					m_RectMinThumb.fLeft = m_RectTrack.fRight - Cst_MinSize;
				}
			}
			break;
		}
		// Vertical
		case tDisplay::Left:
		case tDisplay::Right: {
			m_RectThumb.fTop = m_RectTrack.fTop + RefToPixel(m_Position);
			m_RectThumb.fBottom = m_RectThumb.fTop + RefToPixel(m_Page);

			m_RectMinThumb = m_RectThumb;
			if (m_RectMinThumb.height() < Cst_MinSize) {
				m_RectMinThumb.fBottom = m_RectThumb.fTop + Cst_MinSize;
				if (m_RectMinThumb.fBottom > m_RectTrack.fBottom) {
					m_RectMinThumb.fBottom = m_RectTrack.fBottom;
					m_RectMinThumb.fTop = m_RectTrack.fBottom - Cst_MinSize;
				}
			}

			break;
		}
		default: {}
		}
	}

    void tScrollBar::SendScroll() {
        if (m_Receptor != nullptr) {
            switch (Display()) {
                    // Horizontal
                case tDisplay::Top:
                case tDisplay::Bottom: {
                    m_Receptor->onScrollHorizontal(this, m_Position);
                    break;
                }
                    // Vertical
                case tDisplay::Left:
                case tDisplay::Right: {
                    m_Receptor->onScrollVertical(this, m_Position);
                    break;
                }
                default :{
                }
            }
        }
    }

	
	SkScalar tScrollBar::PixelToRef(SkScalar sPixel) {
		return((sPixel * m_Total) / PixelTrack());
	}

	SkScalar tScrollBar::RefToPixel(SkScalar sPosition) {
		// Sub size of thumb of total pixel
		return((sPosition / m_Total) * PixelTrack());
	}

	void tScrollBar::ResetPosition() {
		if (m_Position < 0) m_Position = 0;
		if (m_Position > m_Total - m_Page) m_Position = m_Total - m_Page;
	}

	void tScrollBar::SetPixelPosition(SkScalar sPixel) {
		m_Position = PixelToRef(sPixel);
		ResetPosition();
		if (m_Position > (m_Total - m_Page)) m_Position = m_Total - m_Page;
		SetRectThumb();
		SendScroll();
		InvalidateSelf();
	}

	void tScrollBar::SetPosition(SkScalar sPosition) {
		m_Position = sPosition;
		ResetPosition();
		SetRectThumb();
		SendScroll();
		InvalidateSelf();
	}

	SkScalar tScrollBar::RelativePosition(SkRect sRect, SkScalar sX, SkScalar sY) {
		switch (Display()) {
		// Horizontal
		case tDisplay::Top:
		case tDisplay::Bottom: {
			return(sX - sRect.fLeft);
			break;
		}
		// Vertical
		case tDisplay::Left:
		case tDisplay::Right: {
			return(sY - sRect.fTop);
			break;
		}
		default: { 
			break; 
		}
		}
		return(0);
	}
	
	tWidget* tScrollBar::Receptor() { return(m_Receptor); }
	void tScrollBar::Receptor(tWidget* sWidget) { m_Receptor = sWidget; };

	SkScalar tScrollBar::Total() { return(m_Total); }
	void tScrollBar::Total(SkScalar sValue) { 
		m_Total = sValue; 
		SetStaticRect();
	}

	SkScalar tScrollBar::Page() { return(m_Page); }
	void tScrollBar::Page(SkScalar sValue) { 
		m_Page = sValue;
		SetRectThumb();
	}

	SkScalar tScrollBar::Step() { return(m_Step); }
	void tScrollBar::Step(SkScalar sValue) { m_Step = sValue; }

	SkScalar tScrollBar::Position() { return(m_Position); }
	void tScrollBar::Position(SkScalar sValue) { 
		if (m_Position != sValue) {
			m_Position = sValue;
			if (m_Position < 0) m_Position = 0;
			if (m_Position > m_Total - m_Page) m_Position = m_Total - m_Page;
			SetRectThumb();
			InvalidateSelf();
		}
	}

	tBool tScrollBar::IsArrow() { return(m_IsArrow); }
	void tScrollBar::IsArrow(tBool sValue) { m_IsArrow = sValue; }

	void tScrollBar::PaintArrow(SkPath* sPath, SkRect sRect, SkUI::tDisplay sDisplay) {
        /*
		switch (sDisplay) {
		case tDisplay::Top: {
			sPath->moveTo(SkPoint(sRect.fLeft, sRect.fBottom));
			sPath->lineTo(SkPoint(sRect.fRight, sRect.fBottom));
			sPath->lineTo(SkPoint(sRect.fLeft + (sRect.fRight - sRect.fLeft) / 2, sRect.fTop));
			sPath->moveTo(SkPoint(sRect.fLeft, sRect.fBottom));
			break;
		}
		case tDisplay::Bottom: {
			sPath->moveTo(SkPoint(sRect.fLeft, sRect.fTop));
			sPath->lineTo(SkPoint(sRect.fRight, sRect.fTop));
			sPath->lineTo(SkPoint(sRect.fLeft + (sRect.fRight - sRect.fLeft) / 2, sRect.fBottom));
			sPath->moveTo(SkPoint(sRect.fLeft, sRect.fTop));
			break;
		}
		case tDisplay::Left: {
			sPath->moveTo(SkPoint(sRect.fRight, sRect.fTop));
			sPath->lineTo(SkPoint(sRect.fRight, sRect.fBottom));
			sPath->lineTo(SkPoint(sRect.fLeft, sRect.fTop + (sRect.fBottom - sRect.fTop) / 2));
			sPath->lineTo(SkPoint(sRect.fRight, sRect.fTop));
			break;
		}
		case tDisplay::Right: {
			sPath->moveTo(SkPoint(sRect.fLeft, sRect.fTop));
			sPath->lineTo(SkPoint(sRect.fLeft, sRect.fBottom));
			sPath->lineTo(SkPoint(sRect.fRight, sRect.fTop + (sRect.fBottom - sRect.fTop) / 2));
			sPath->lineTo(SkPoint(sRect.fLeft, sRect.fTop));
			break;
		}
		}
         */
	}

	
	void tScrollBar::ApplyFormat() {
		tWidget::ApplyFormat();
		m_DelegateScrollBar.InitFormat(Window()->FormatRoot(), "scrollbar", m_Id);
		m_DelegateThumb.InitFormat(Window()->FormatRoot(), "scrollbar.thumb", m_Id);
	}

	tBool tScrollBar::onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) {
		tWidget::onMouseDown(sX, sY, sKey);
		Window()->Capture(this);
		m_Type = tScrollBarType::tNothing;
		if (m_RectArrowTop.contains(sX, sY)) {
			m_Type = tScrollBarType::tArrowTop;
			SkScalar wPosition = m_Position - m_Step;
			SetPosition(wPosition);
			m_StepScroll = -m_Step;
			m_Delay = 5; 
			this->Window()->AddTimer(this, tDuration(0.05));
		} else
		if (m_RectArrowBottom.contains(sX, sY)) {
			m_Type = tScrollBarType::tArrowBottom;
			SkScalar wPosition = m_Position + m_Step;
			m_StepScroll = m_Step;
			m_Delay = 5;
			SetPosition(wPosition);
			this->Window()->AddTimer(this, tDuration(0.05));
		} else
		if (m_RectMinThumb.contains(sX, sY)) {
			m_Type = tScrollBarType::tThumb;
			m_PixelDiffThumb = RelativePosition(m_RectThumb, sX, sY);
			SkScalar wPixelPosition = RelativePosition(m_RectTrack, sX, sY);
			wPixelPosition -= m_PixelDiffThumb;
			SetPixelPosition(wPixelPosition);
		} else
		if (m_RectTrack.contains(sX, sY)) {
			m_Type = tScrollBarType::tTrack;
			SkScalar wPixelPosition = RelativePosition(m_RectTrack, sX, sY);
			SkScalar wNewPosition;
			if (wPixelPosition > RefToPixel(m_Position)) {
				wNewPosition = m_Position + m_Page;
				m_StepScroll = m_Page;
			} else {
				wNewPosition = m_Position - m_Page;
				m_StepScroll = -m_Page;
			}
			SetPosition(wNewPosition);
			m_PixelDiffThumb = SkMax(Cst_MinSize / 2, RefToPixel(m_Page) / 2);
			m_TrackRefPosition = SkMax(0,PixelToRef(wPixelPosition - m_PixelDiffThumb));


			m_Delay = 5;
			this->Window()->AddTimer(this, tDuration(0.05));
		}
		m_Clicked = true;
		return(true);
	}
	
	tBool tScrollBar::onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) {
		tWidget::onMouseUp(sX, sY, sKey);
		Window()->Capture(nullptr);
		switch (m_Type) {
		case tScrollBarType::tArrowTop: {
			this->Window()->DeleteTimer(this);
			break;
		}
		case tScrollBarType::tArrowBottom: {
			this->Window()->DeleteTimer(this); 
			break;
		}
		case tScrollBarType::tThumb: {
			SkScalar wPixelPosition = RelativePosition(m_RectTrack, sX, sY);
			wPixelPosition -= m_PixelDiffThumb;
			SetPixelPosition(wPixelPosition);
			break;
		}
		case tScrollBarType::tTrack: {
			this->Window()->DeleteTimer(this);
			break;
		}
		case tScrollBarType::tNothing: {
			break;
		}
		}
		m_Clicked = false;
		return(true);
	}

	tBool tScrollBar::onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
		tWidget::onMouseMove(sX, sY, sModifierKey);
		if (m_Clicked) {
			switch (m_Type) {
			case tScrollBarType::tArrowTop: {
				break;
			}
			case tScrollBarType::tArrowBottom: {
				break;
			}
			case tScrollBarType::tThumb: {
				SkScalar wPixelPosition = RelativePosition(m_RectTrack, sX, sY);
				wPixelPosition -= m_PixelDiffThumb;
				SetPixelPosition(wPixelPosition);
				break;
			}
			case tScrollBarType::tTrack: {
				break;
			}
			case tScrollBarType::tNothing: {
				break;
			}
			}
		}
		return(true);
	}


    void tScrollBar::onPaint(SkCanvas * sCanvas) {
		SkPaint wPaint;
		SkColor wColor = t_Color::White;

		wPaint.setStyle(SkPaint::kFill_Style);
		
		if (m_DelegateScrollBar.Format() != nullptr) {
			m_DelegateScrollBar.Rect(m_RectTrack);
			m_DelegateScrollBar.SetMarginBorderAndPadding(m_RectTrack,Zoom());
			// for Padding ClipRect
			sCanvas->save();
			m_DelegateScrollBar.DrawBorder(sCanvas);
			sCanvas->restore();
		} else {
			// A slim rounded track. The thumb is drawn inset so the bar is not a solid block.
			SkRect wTrack = LocalBounds();
			tBool wVertical = Display() == tDisplay::Left || Display() == tDisplay::Right;
			SkScalar wInset = (wVertical ? wTrack.width() : wTrack.height()) * 0.2f;
			if (wInset < 1) wInset = 1;
			wTrack.inset(wInset, wInset);
			if (wTrack.width() > 0 && wTrack.height() > 0) {
				SkScalar wRadius = wVertical ? wTrack.width() / 2 : wTrack.height() / 2;
				wPaint.setAntiAlias(true);
				wPaint.setColor(SkColorSetARGB(255, 232, 235, 239));
				sCanvas->drawRRect(SkRRect::MakeRectXY(wTrack, wRadius, wRadius), wPaint);
			}
		}
		
		// Arrow ==============================================================
		if (m_IsArrow) {
			SkRect wClientRect = LocalBounds();
			tColor wColorBackGround = t_Color::Transparent;
			wColor = t_Color::Black;
			if (m_DelegateScrollBar.Format() != nullptr) {
				wColor = m_DelegateScrollBar.Format()->BackgroundColor().Color();
			}
			wPaint.setColor(wColor);
			
			switch (Display()) {
			// Horizontal
			case tDisplay::Top:
			case tDisplay::Bottom: {
				SkScalar wMargin = wClientRect.height() / 5;
				Inset(wClientRect, wMargin);

				SkPath wPathLeft;
				SkRect wRect = wClientRect;
				GetLeftArrowRect(wRect);

				wPaint.setColor(wColorBackGround);
				sCanvas->drawRect(wRect, wPaint);
				wPaint.setColor(wColor);

				PaintArrow(&wPathLeft, wRect, tDisplay::Left);
				sCanvas->drawPath(wPathLeft, wPaint);

				SkPath wPathRight;
				wRect = wClientRect;
				GetRightArrowRect(wRect);

				wPaint.setColor(wColorBackGround);
				sCanvas->drawRect(wRect, wPaint);
				wPaint.setColor(wColor);

				PaintArrow(&wPathRight, wRect, tDisplay::Right);
				sCanvas->drawPath(wPathRight, wPaint);
				break;
			}
			// Vertical
			case tDisplay::Left:
			case tDisplay::Right: {
				SkScalar wMargin = wClientRect.width() / 5;
				Inset(wClientRect, wMargin);

				SkPath wPathTop;
				SkRect wRect = wClientRect;
				GetTopArrowRect(wRect);

				wPaint.setColor(wColorBackGround);
				sCanvas->drawRect(wRect, wPaint);
				wPaint.setColor(wColor);

				PaintArrow(&wPathTop, wRect, tDisplay::Top);
				sCanvas->drawPath(wPathTop, wPaint);

				SkPath wPathBottom;
				wRect = wClientRect;
				GetBottomArrowRect(wRect);

				wPaint.setColor(wColorBackGround);
				sCanvas->drawRect(wRect, wPaint);
				wPaint.setColor(wColor);

				PaintArrow(&wPathBottom, wRect, tDisplay::Bottom);
				sCanvas->drawPath(wPathBottom, wPaint);
				break;
			}
			default:
				break;
			}
		} // end of m_IsArrow

		// Rect Thumb
		if (m_DelegateThumb.Format() != nullptr) {
			m_DelegateThumb.Rect(m_RectMinThumb);
			m_DelegateThumb.SetMarginBorderAndPadding(m_RectMinThumb, Zoom());
			m_DelegateThumb.DrawBorder(sCanvas);
		}
		else {
			SkRect wThumb = m_RectMinThumb;
			tBool wVertical = Display() == tDisplay::Left || Display() == tDisplay::Right;
			SkScalar wPad = (wVertical ? LocalBounds().width() : LocalBounds().height()) * 0.22f;
			if (wPad < 1) wPad = 1;
			wThumb.inset(wPad, wPad);
			if (wThumb.width() > 1 && wThumb.height() > 1) {
				SkScalar wRadius = wVertical ? wThumb.width() / 2 : wThumb.height() / 2;
				wPaint.setAntiAlias(true);
				wPaint.setColor(SkColorSetARGB(255, 120, 130, 144));
				sCanvas->drawRRect(SkRRect::MakeRectXY(wThumb, wRadius, wRadius), wPaint);
			}
		}
    }
	
	tBool tScrollBar::onResize(SkScalar sWidth, SkScalar sHeight) {
		tWidget::onResize(sWidth, sHeight);
		SetStaticRect();
		SetRectThumb();
		return(true);
	}

	void tScrollBar::onTimer() {
		if (m_Delay > 0) { m_Delay--; return; }
		SkScalar wPosition = m_Position + m_StepScroll;
		SetPosition(wPosition);
		if (m_Type == tScrollBarType::tTrack) {
			if (m_StepScroll < 0) {
				if (m_Position <= m_TrackRefPosition ) {
					SetPosition(m_TrackRefPosition);
					m_Type = tScrollBarType::tThumb;
					this->Window()->DeleteTimer(this);
				}
			} else {
				if (m_TrackRefPosition >= m_Position) {
					SetPosition(m_TrackRefPosition);
					m_Type = tScrollBarType::tThumb;
					this->Window()->DeleteTimer(this);
				}

			}
		}
	}
}
