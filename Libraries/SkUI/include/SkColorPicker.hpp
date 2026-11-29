//=============================================================================
// SKWidget ColorPicker
/**
 * @page ColorPicker
 * @par
 * @par HSV color picker: a hue ring around a saturation/value square.
 * Every opaque RGB color is reachable. The ring sets the hue, the square
 * sets saturation (left to right) and value (bottom to top).
 */
 //=============================================================================
#ifndef SkColorPicker_hpp
#define SkColorPicker_hpp

#include "SkWidget.hpp"
#include "SkDelegateText.hpp"
#include "SkFormatCss.hpp"
#include "SkSignal.hpp"

#include <SkApplication.hpp>

using namespace SkRoot;

namespace SkUI {


	class tColorPicker;
	// Visitor ColorPicker =======================================================
	class tVisitorColorPicker : public tVisitor {
	public:
		tVisitorColorPicker();

		virtual void onClick(tColorPicker* sSender, SkColor sColor);
	};
	// ColorPicker Widget =========================================================
	class tColorPicker : public tWidget {
	protected:
		virtual tString InternalClass() override;
		// A missing height becomes a square of the content width.
		void IntrinsicText(SkScalar& sWidth, SkScalar& sHeight) override;
	private:
		// Which part the pointer grabbed on press. Drag keeps it until release.
		enum class tDrag { None, Hue, SaturationValue };

		// Current color as HSV: hue 0..360, saturation and value 0..1.
		SkScalar				m_Hue;
		SkScalar				m_Saturation;
		SkScalar				m_Value;
		tDrag					m_Drag;

		// Geometry of the last layout, from the padding rect.
		SkPoint					m_Center;
		SkScalar				m_RadiusMin;
		SkScalar				m_RadiusMax;
		SkRect					m_Square;

		tVisitorColorPicker	m_VisitorDefault;
		tVisitorColorPicker* GetVisitor();

		// Ring, hole and square from the padding rect.
		void ComputeGeometry();
		// Hue in degrees of a point relative to the center.
		SkScalar HueByPoint(SkScalar sX, SkScalar sY);
		// Moves the pointer position into the grabbed part. Emits Changed when the color differs.
		void Drag(SkScalar sX, SkScalar sY);
		// Stores the new HSV, repaints and notifies when the RGB color differs.
		void SetHSV(SkScalar sHue, SkScalar sSaturation, SkScalar sValue);
		void PaintRing(SkCanvas* sCanvas);
		void PaintSquare(SkCanvas* sCanvas);
		void PaintMarker(SkCanvas* sCanvas, SkPoint sPoint);
	public:
		// Emitted when the color changes, on press, drag or Color().
		tSignal<tColorPicker*, SkColor> Changed;
		tColorPicker();
		tColorPicker(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tColorPicker();

		// Typed visitor. Hides tWidget::Visitor so a foreign visitor class is a compile error.
		void Visitor(tVisitorColorPicker* sVisitor);
		tVisitorColorPicker* Visitor();

		// Opaque color. Alpha is ignored.
		void Color(SkColor sColor);
		SkColor Color();

		// <color_picker ... color="#RRGGBB"/>
		void ReadXML(tXmlNode* sNode) override;

		virtual void ApplyFormat() override;

		virtual tBool onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
		virtual tBool onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
		virtual tBool onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;

		virtual void onPaint(SkCanvas* sCanvas) override;

		virtual tBool onResize(SkScalar sWidth, SkScalar sHeight) override;

	};
} // end of namespace SkUI

#endif


