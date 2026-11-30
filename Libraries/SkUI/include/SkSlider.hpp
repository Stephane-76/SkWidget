//=============================================================================
// SkSlider Element Slider
/**
 * @page SkSlider
 * @par
 * @par SkSlider defines the system for tracking valued
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkSlider_hpp
#define SkSlider_hpp

#include "SkWidget.hpp"
#include "SkSignal.hpp"

using namespace SkRoot;

namespace SkUI {

	enum class tSliderType : tByte {
		tMain,
		tTrack,
		tNothing
	};

	enum class tSliderOrientation : tByte {
		tHorz,
		tVert
	};

class tSlider : public tWidget {
	protected:
		virtual tString InternalClass() override;
	private:
		//! Receptor Widget of Slider (must have methods onScrollHorizontal or onScrollVertical)
		tWidget* m_Receptor;

		tSliderOrientation m_SliderOrientation;

		//! Size total of element
		SkScalar m_Total;
		//! Size page Main 
		SkScalar m_MainSize;
		
		SkScalar m_Step;

		//! Delay for mouse down on track
		SkScalar m_StepScroll;
		tInt	 m_Delay;
		// For Track & Time
		SkScalar m_TrackRefPosition;

		//! Position 
		SkScalar m_Position;

		SkRect	m_RectMain;

		SkRect	m_RectTrack;

		tDelegateCss m_DelegateSlider;
		tDelegateCss m_DelegateMain;

		tSliderType	   m_Type;
		SkScalar	   m_PixelDiffMain;

		tBool m_Clicked;

		SkScalar PixelTrack();

		void SetStaticRect();
		void SetRectMain();

		SkScalar PixelToRef(SkScalar sPixel);
		SkScalar RefToPixel(SkScalar sPosition);

		void ResetPosition();

		void SetPixelPosition(SkScalar sPixel);
		void SetPosition(SkScalar sPosition);

		void SendValue();

		SkScalar RelativePosition(SkRect sRect, SkScalar sX, SkScalar sY);
	public:
		// Emitted when the thumb moves, with the position in the same unit as Total().
		tSignal<tSlider*, SkScalar> Changed;
		tSlider();
		tSlider(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);

		virtual ~tSlider();

		tWidget* Receptor();
		void Receptor(tWidget* sWidget);

		SkScalar Total();
		void Total(SkScalar sValue);

		SkScalar MainSize();
		void MainSize(SkScalar sValue);

		SkScalar Step();
		void Step(SkScalar sValue);

		SkScalar Position();
		void Position(SkScalar sValue);


		void ApplyFormat() override;

		tBool onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) override;
		tBool onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) override;
		tBool onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;

		void onPaint(SkCanvas* sCanvas) override;

		tBool onResize(SkScalar sWidth, SkScalar sHeight) override;

		void onTimer() override;
	};


}

#endif