//=============================================================================
// SkScrollView Element ScrollView
/**
 * @page SkScroll
 * @par
 * @par SkScroll defines view with scroll
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkScrollView_hpp
#define SkScrollView_hpp

#include "SkScrollBar.hpp"

#include "SkAccelerometer.hpp"

namespace SkUI {

	class tScrollView : public tWidget {
	protected:
		tAccelerometer m_Accelerometer;

		// Both bars are fixed children of the view. They are shown only when the
		// content is larger than the viewport along their axis.
		tScrollBar* m_VertScrollBar;
		tScrollBar* m_HorzScrollBar;
		// Thickness of the bars in pixels.
		SkScalar m_ScrollBarSize;
		// Visible part of the content, in local coordinates, bars excluded.
		SkRect	m_Viewport;

		SkPoint m_PosScroll;
		SkPoint	m_SizeScroll;

		// Rubber band: displacement beyond the first or last edge during a
		// trackpad / Magic Mouse gesture. Springs back to zero on a timer.
		SkPoint	m_Overscroll;
		// Fingers on the device: the band holds until they lift.
		tBool	m_ScrollGesture;
		// Momentum events that stretched the band: a fling hits the edge for a
		// few of them, then the rest of its momentum is dropped. Also counts a
		// shrinking wheel stream, which is how a browser delivers that tail.
		tInt	m_MomentumPushes;
		// Magnitude of the last wheel delta, to tell a flick's tail from a pull.
		SkScalar m_LastWheelMag;
		std::chrono::steady_clock::time_point m_LastScrollTime;
		// Last spring-back tick, so the damping follows real time.
		std::chrono::steady_clock::time_point m_BounceTime;

		SkPoint	m_LastPosition;
		tBool	m_MouseDown;

		virtual tString InternalClass() override;

		/// @brief      Get ScrollPos.
		/// @return		SkPoint
		virtual SkPoint ScrollPos() override;
				
		void CreateScrollBars();
		// Far edge of the flow children: the scrollable size.
		void MeasureContent();
		// Shows the bars that are needed and pins them along the viewport edges.
		void PlaceScrollBars(tBool sVert, tBool sHorz);
		// Feeds total, page and position to the visible bars.
		void ResetScrollBar();
		// Largest scroll offset on each axis (content minus viewport, never negative).
		SkPoint MaxScroll();
		// Moves one axis by a pixel delta; what goes past an edge becomes a damped overscroll.
		void ScrollAxis(SkScalar& sPos, SkScalar& sOver, SkScalar sMax, SkScalar sDelta);
		// One animation tick of the spring back. False once the band is at rest.
		tBool StepOverscroll();
		void CancelOverscroll();
	private:
	public:
		tScrollView();
		tScrollView(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);

		virtual ~tScrollView();

		// Replaces the built-in bar by an external one (nullptr: no bar on that axis).
		void VertScrollBar(tScrollBar* sScrollBar);
		tScrollBar* VertScrollBar();
		
		void HorzScrollBar(tScrollBar* sScrollBar);
		tScrollBar* HorzScrollBar();

		void ScrollBarSize(SkScalar sSize);
		SkScalar ScrollBarSize();

		void SizeScroll(tUnitCss sUnitWidt, tUnitCss sUnitHeight);

		void ResetScrollPos();

		// Scrolls the smallest amount that brings the descendant fully into the
		// viewport. A widget taller than the viewport aligns its top edge.
		void EnsureVisible(tWidget* sDescendant) override;

		void ReadXML(tXmlNode* sNode) override;
		void Properties(vector<tPropertyDesc>& sList) override;
		tBool PropertyText(const tChar* sName, tString& sValue) override;
		tBool SetPropertyText(const tChar* sName, const tString& sValue) override;

		void ApplyFormat() override;

		void onPaint(SkCanvas* sCanvas) override;

		tBool onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) override;
		tBool onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) override;
		tBool onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) override;

		tBool onMouseWheel(SkScalar sDelta, skui::ModifierKey sModifierKey) override;
		tBool onMouseScroll(SkScalar sDeltaX, SkScalar sDeltaY, tBool sPixels, tScrollPhase sPhase, skui::ModifierKey sModifierKey) override;

		tBool onResize(SkScalar sWidth, SkScalar sHeight) override;

		void onTimer() override;

        void onScrollVertical(tWidget* sSender, SkScalar& sPosition) override;
        void onScrollHorizontal(tWidget* sSender, SkScalar& sPosition) override;
 
		void onInertia(SkScalar sX, SkScalar sY) override;		
	};
}
#endif

	
