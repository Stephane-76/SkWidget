//=============================================================================
// SkScrollBox Element Scroll Box
/**
 * @page SkScrollBoc
 * @par
 * @par SkScrollBox defines the system for elevator
 */
 //! Class ancestor of all classes
//=============================================================================

#include "../include/SkSlider.hpp"
#include "../include/SkWindow.hpp"

namespace SkUI {

	tSlider::tSlider() :
		tWidget(),
		m_Receptor(nullptr),
		m_SliderOrientation(tSliderOrientation::tHorz),
		m_Total(100),
		m_MainSize(10),
		m_Step(1),
		m_StepScroll(0),
		m_Delay(0),
		m_TrackRefPosition(0),
		m_Position(0),
		m_RectMain(),
		m_RectTrack(),
		m_DelegateSlider(),
		m_DelegateMain(),
		m_Type(tSliderType::tNothing),
		m_PixelDiffMain(0),
		m_Clicked(false) {}

	tSlider::tSlider(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) : 
		tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable),
		m_Receptor(nullptr), 
		m_SliderOrientation(tSliderOrientation::tHorz),
		m_Total(100),
		m_MainSize(10),
		m_Step(5),
		m_StepScroll(0), 
		m_Delay(0),
		m_TrackRefPosition(0),
		m_Position(0),
		m_RectMain(),
		m_RectTrack(),
		m_DelegateSlider(),
		m_DelegateMain(),
		m_Type(tSliderType::tNothing),
		m_PixelDiffMain(0),
		m_Clicked(false) {}

	tSlider::~tSlider() {}

	tString tSlider::InternalClass() { return("slider"); }


	SkScalar tSlider::PixelTrack() {
		switch (m_SliderOrientation) {
		// Horizontal
		case tSliderOrientation::tHorz : {
			SkScalar wPixelTrack = LocalBounds().width();
			return(wPixelTrack);
		}
		// Vertical
		case tSliderOrientation::tVert: {
			SkScalar wPixelTrack = LocalBounds().height();
			return(wPixelTrack);
		}
		default: {}
		}
		return(0);
	}


	void tSlider::SetStaticRect() {
		SkRect wClientRect = LocalBounds();
		m_RectTrack = wClientRect;
	}

	void tSlider::SetRectMain() {
		m_RectMain = m_RectTrack;

		switch (m_SliderOrientation) {
		// Horizontal
		case tSliderOrientation::tHorz: {
			m_RectMain.fLeft = m_RectTrack.fLeft + RefToPixel(m_Position);
			m_RectMain.fRight = m_RectMain.fLeft + RefToPixel(m_MainSize);
			break;
		}
		// Vertical
		case tSliderOrientation::tVert: {
			m_RectMain.fTop = m_RectTrack.fTop + RefToPixel(m_Position);
			m_RectMain.fBottom = m_RectMain.fTop + RefToPixel(m_MainSize);
			break;
		}
		default: {}
		}
	}

	void tSlider::SendValue() {
		if (m_Receptor != nullptr) {
				m_Receptor->onSetValue(this, m_Position);
		}
		Changed.Emit(this, m_Position);
	}
		
	SkScalar tSlider::PixelToRef(SkScalar sPixel) {
		return((sPixel * m_Total) / PixelTrack());
	}

	SkScalar tSlider::RefToPixel(SkScalar sPosition) {
		// Sub size of Main of total pixel
		return((sPosition / m_Total) * PixelTrack());
	}

	void tSlider::ResetPosition() {
		if (m_Position < 0) m_Position = 0;
		if (m_Position > m_Total - m_MainSize) m_Position = m_Total - m_MainSize;
	}

	void tSlider::SetPixelPosition(SkScalar sPixel) {
		m_Position = PixelToRef(sPixel);
		ResetPosition();
		if (m_Position > (m_Total - m_MainSize)) m_Position = m_Total - m_MainSize;
		SetRectMain();
		SendValue();
		InvalidateSelf();
	}

	void tSlider::SetPosition(SkScalar sPosition) {
		m_Position = sPosition;
		ResetPosition();
		SetRectMain();
		SendValue();
		InvalidateSelf();
	}

	SkScalar tSlider::RelativePosition(SkRect sRect, SkScalar sX, SkScalar sY) {
		switch (m_SliderOrientation) {
		// Horizontal
		case tSliderOrientation::tHorz: {
			return(sX - sRect.fLeft);
			break;
		}
		// Vertical
		case tSliderOrientation::tVert: {
			return(sY - sRect.fTop);
		}
		default: {}
		}
		return(0);
	}
	
	tWidget* tSlider::Receptor() { return(m_Receptor); }
	void tSlider::Receptor(tWidget* sWidget) { m_Receptor = sWidget; };

	SkScalar tSlider::Total() { return(m_Total); }
	void tSlider::Total(SkScalar sValue) { 
		m_Total = sValue; 
		SetStaticRect();
	}

	SkScalar tSlider::MainSize() { return(m_MainSize); }
	void tSlider::MainSize(SkScalar sValue) { 
		m_MainSize = sValue;
		SetRectMain();
	}

	SkScalar tSlider::Step() { return(m_Step); }
	void tSlider::Step(SkScalar sValue) { m_Step = sValue; }

	SkScalar tSlider::Position() { return(m_Position); }
	void tSlider::Position(SkScalar sValue) { 
		if (m_Position != sValue) {
			m_Position = sValue;
			if (m_Position < 0) m_Position = 0;
			if (m_Position > m_Total) m_Position = m_Total;
			SetRectMain();
			InvalidateSelf();
		}
	}

	
	void tSlider::ApplyFormat() {
		tWidget::ApplyFormat();
		m_DelegateSlider.InitFormat(Window()->FormatRoot(), "slider", m_Id);
		m_DelegateMain.InitFormat(Window()->FormatRoot(), "slider.main", m_Id);
		SetStaticRect();
		SetRectMain();
	}

	tBool tSlider::onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) {
		tWidget::onMouseDown(sX, sY, sKey);
		Window()->Capture(this);
		m_Type = tSliderType::tNothing;
		if (m_RectMain.contains(sX, sY)) {
			m_Type = tSliderType::tMain;
			m_PixelDiffMain = RelativePosition(m_RectMain, sX, sY);
			SkScalar wPixelPosition = RelativePosition(m_RectTrack, sX, sY);
			wPixelPosition -= m_PixelDiffMain;
			SetPixelPosition(wPixelPosition);
		} else
		if (m_RectTrack.contains(sX, sY)) {
			m_Type = tSliderType::tTrack;
			SkScalar wPixelPosition = RelativePosition(m_RectTrack, sX, sY);
			SkScalar wNewPosition;
			if (wPixelPosition > RefToPixel(m_Position)) {
				wNewPosition = m_Position + m_MainSize;
				m_StepScroll = m_MainSize;
			} else {
				wNewPosition = m_Position - m_MainSize;
				m_StepScroll = -m_MainSize;
			}
			SetPosition(wNewPosition);
			m_PixelDiffMain = SkMax(0, RefToPixel(m_MainSize) / 2);
			m_TrackRefPosition = SkMax(0,PixelToRef(wPixelPosition - m_PixelDiffMain));


			m_Delay = 5;
			this->Window()->AddTimer(this, tDuration(0.05));
		}
		m_Clicked = true;
		return(true);
	}
	
	tBool tSlider::onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) {
		tWidget::onMouseUp(sX, sY, sKey);
		Window()->Capture(nullptr);
		switch (m_Type) {
		case tSliderType::tMain: {
			SkScalar wPixelPosition = RelativePosition(m_RectTrack, sX, sY);
			wPixelPosition -= m_PixelDiffMain;
			SetPixelPosition(wPixelPosition);
			break;
		}
		case tSliderType::tTrack: {
			this->Window()->DeleteTimer(this);
			break;
		}
		case tSliderType::tNothing: {
			break;
		}
		}
		m_Clicked = false;
		return(true);
	}

	tBool tSlider::onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
		tWidget::onMouseMove(sX, sY, sModifierKey);
		if (m_Clicked) {
			switch (m_Type) {
			case tSliderType::tMain: {
				SkScalar wPixelPosition = RelativePosition(m_RectTrack, sX, sY);
				wPixelPosition -= m_PixelDiffMain;
				SetPixelPosition(wPixelPosition);
				break;
			}
			case tSliderType::tTrack: {
				break;
			}
			case tSliderType::tNothing: {
				break;
			}
			}
		}
		return(true);
	}


    void tSlider::onPaint(SkCanvas * sCanvas) {
		SkPaint wPaint;
		SkColor wColor = t_Color::White;
		SkScalar wOpacity = 1;

		wPaint.setStyle(SkPaint::kFill_Style);
		
		if (m_DelegateSlider.Format() != nullptr) {
			m_DelegateSlider.Rect(m_RectTrack);
			m_DelegateSlider.SetMarginBorderAndPadding(m_RectTrack,Zoom());
			// for Padding ClipRect
			sCanvas->save();
			m_DelegateSlider.DrawBorder(sCanvas);
			sCanvas->restore();
		} else {
			wColor = t_Color::LightGray;
			wPaint.setColor(wColor);
			wPaint.setAlpha(U8CPU(wOpacity * 255));
			sCanvas->drawRect(LocalBounds(), wPaint);
		}

		if (m_DelegateSlider.Format() == nullptr) {
			wColor = t_Color::LightGray;
			wPaint.setColor(wColor);
			sCanvas->drawRect(m_RectTrack, wPaint);
		}
		
		// Rect Main
		if (m_DelegateMain.Format() != nullptr) {
			m_DelegateMain.Rect(m_RectMain);
			m_DelegateMain.SetMarginBorderAndPadding(m_RectMain, Zoom());
			m_DelegateMain.DrawBorder(sCanvas);
		}
		else {
			wColor = t_Color::Gray;
			wPaint.setColor(wColor);
			wOpacity = 1;
			wPaint.setAlpha(U8CPU(wOpacity * 255));
			sCanvas->drawRect(m_RectMain, wPaint);
		}
    }
	
	tBool tSlider::onResize(SkScalar sWidth, SkScalar sHeight) {
		tWidget::onResize(sWidth, sHeight);
		SetStaticRect();
		SetRectMain();
		return(true);
	}

	void tSlider::onTimer() {
		if (m_Delay > 0) { m_Delay--; return; }
		SkScalar wPosition = m_Position + m_StepScroll;
		SetPosition(wPosition);
		if (m_Type == tSliderType::tTrack) {
			if (m_StepScroll < 0) {
				if (m_Position <= m_TrackRefPosition ) {
					SetPosition(m_TrackRefPosition);
					m_Type = tSliderType::tMain;
					this->Window()->DeleteTimer(this);
				}
			} else {
				if (m_TrackRefPosition >= m_Position) {
					SetPosition(m_TrackRefPosition);
					m_Type = tSliderType::tMain;
					this->Window()->DeleteTimer(this);
				}

			}
		}
	}
}