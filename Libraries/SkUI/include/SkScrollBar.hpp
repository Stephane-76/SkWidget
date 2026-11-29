//=============================================================================
// SkScrollBox Element Scroll Box
/**
 * @page SkScrollBoc
 * @par
 * @par SkScrollBox defines the system for elevator
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkScrollBar_hpp
#define SkScrollBar_hpp

#include "SkWidget.hpp"

using namespace SkRoot;

namespace SkUI {

	enum class tScrollBarType : tByte {
		tArrowTop,
		tArrowBottom,
		tThumb,
		tTrack,
		tNothing
	};

	const tInt Cst_MinSize = 20;
class tScrollBar : public tWidget {
	private:
		//! Receptor Widget of ScrollBar (must have methods onScrollHorizontal or onScrollVertical)
		tWidget* m_Receptor;
		//! Size total of element
		SkScalar m_Total;
		//! Size page thumb 
		SkScalar m_Page;
		//! Step for arrow top and down
		SkScalar m_Step;

		//! Delay for arrow mouse down
		SkScalar m_StepScroll;
		tInt	 m_Delay;
		// For Track & Time
		SkScalar m_TrackRefPosition;

		//! Position 
		SkScalar m_Position;

		SkRect	m_RectThumb;
		//! Rect with minimum size (visible)
		SkRect  m_RectMinThumb;

		SkRect	m_RectTrack;
		SkRect	m_RectArrowTop;
		SkRect	m_RectArrowBottom;

		tDelegateCss m_DelegateScrollBar;
		tDelegateCss m_DelegateThumb;

		tBool	m_IsArrow;

		tScrollBarType m_Type;
		SkScalar	   m_PixelDiffThumb;

		tBool	m_Clicked;

		void GetTopArrowRect(SkRect& wRect);
		void GetBottomArrowRect(SkRect& wRect);

		void GetLeftArrowRect(SkRect& wRect);
		void GetRightArrowRect(SkRect& wRect);

		SkScalar PixelTrack();

		void SetStaticRect();
		void SetRectThumb();

		SkScalar PixelToRef(SkScalar sPixel);
		SkScalar RefToPixel(SkScalar sPosition);

		void ResetPosition();

		void SetPixelPosition(SkScalar sPixel);
		void SetPosition(SkScalar sPosition);

		void SendScroll();

		SkScalar RelativePosition(SkRect sRect, SkScalar sX, SkScalar sY);
	public:
		tScrollBar();
		tScrollBar(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);

		virtual ~tScrollBar();

		tWidget* Receptor();
		void Receptor(tWidget* sWidget);

		SkScalar Total();
		void Total(SkScalar sValue);

		SkScalar Page();
		void Page(SkScalar sValue);

		SkScalar Step();
		void Step(SkScalar sValue);

		SkScalar Position();
		void Position(SkScalar sValue);

		tBool IsArrow();
		void IsArrow(tBool sValue);

		void PaintArrow(SkPath* sPath, SkRect sRect, SkUI::tDisplay sDisplay);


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