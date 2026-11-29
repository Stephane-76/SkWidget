//=============================================================================
// SKDelegatCss Get and Paint Format Css (Border Shadow)
/**
 * @page SKDelegatCss
 * @par
 * @par SKDelegatCss Allows to recover the css format.
 *                   And especially to draw borders and shadows.
 */
//=============================================================================
#ifndef Sk_DelegateCss_hpp
#define Sk_DelegateCss_hpp

#define NOMINMAX

#include "SkiaInclude.hpp"

#include <SkFormatRoot.hpp>

using namespace SkRoot;
using namespace SkFormat;

namespace SkUI {

	enum tBorderPos : tByte { PosLeft, PosTop, PosRight, PosBottom };

	class tWidget;

	//! Gestion des Css Margin Border Padding ======================================
	class tDelegateCss : public tClass {
	private:
		tWidget*		m_Widget; // For Get ParentColor;
		tFormatRoot*	m_FormatRoot;

		// Format ===========================================================
		tMapFormatCss   m_MapFormat;
		// Class, id and item that built m_MapFormat. A new class rebuilds the cascade.
		tString         m_Cascade;
		tFormatCss*	    m_Format; //! Current format, pooled rule or m_Computed
		tFormatCss*     m_Rule;   //! Pooled rule before inheritance
		// Last pseudo passed to SetFormat: root, active, hover, focus, ...
		tString         m_Key;
		// The pooled rules die when the styles are rebuilt (StylesChanged). A
		// delegate whose generation is old drops every pointer it kept before
		// it uses one, then InitFormat builds the cascade again.
		static tInt     s_Generation;
		tInt            m_Generation;
		void CheckGeneration();
		tFormatCss*     m_ParentFormat; //! Parent computed format
		tFormatCss      m_Computed; //! Per-widget copy with inherited fields filled

		void ApplyInherit();

		SkRect			m_Rect;

		SkRect			m_Margin;
		SkRect			m_Padding;
		SkRect			m_Border;
		SkRect			m_MarginBorderPadding;

		SkRect			m_Radius;
		SkRect			m_RadiusShadow;
		tBorderCss		m_BorderLeft;
		tBorderCss		m_BorderTop;
		tBorderCss		m_BorderRight;
		tBorderCss		m_BorderBottom;

		SkScalar		m_Zoom;

		tBool			m_OnePass;

		// Per-widget background written over the computed style. The pooled rule
		// stays shared, so a hover that recopies it does not wipe the tint.
		tBool			m_HasTint;
		tColor			m_Tint;
		void ApplyTint();

		SkRRect			m_Outer;
		SkRRect			m_Inner;

		SkPath			m_InnerPath;
		SkPath			m_OuterPath;

		SkScalar SizeBorder();

		/// @brief		CSS length in layout pixels. Empty units return 0.
		SkScalar LengthPx(tUnitCss& sUnit, SkScalar sRef);

		void BorderIterate(SkCanvas* sCanvas, SkRRect& sOuter, SkRect& sRectInner, SkPoint sRadi[4]);
		void Shadow(SkCanvas* sCanvas, SkRRect& sShape);
	public:
		tDelegateCss();
		~tDelegateCss();

		/// @brief		Call after the format pool was rebuilt. Every delegate forgets the
		///				rules it kept, and Format() is null until the next InitFormat.
		static void StylesChanged();

		// sScreen is the prefix of the rules of the screen the widget is in ("" for none).
		// Each class and the id also look for their prefixed rule, which overlays the global one.
		void InitFormat(tFormatRoot* sFormatRoot, tString sClass, tString sId, tString sItem = "", tString sScreen = "");

		tFormatCss* SetFormat(tFormatRoot* sFormatRoot, tString sKey);

		/// @brief		Fill unset color, font, text-align and text wrap from the parent format.
		/// @param[in]	sParent Parent computed format, or null
		void Inherit(tFormatCss* sParent);

		// Paints sColor as this widget's background. Survives hover, focus and active.
		void TintBackground(tColor sColor);

		tFormatCss* Format();
		// Base rule, without pseudo-class. Layout properties come from here only,
		// so a hover or focus never moves the children. Null before InitFormat.
		tFormatCss* RootFormat();
		// Pseudo currently shown. "root" until SetFormat picks another.
		tString Key();

		tBool HasSpeudoClass(tString sKey);

		void Rect(SkRect sRect);
		SkRect Rect();

		void SetMarginBorderAndPadding(SkRect sRect,SkScalar sZoom);

		void SetMarginBorderAndPadding(tWidget* sWidget);
		void DrawBorder(SkCanvas* sCanvas);

		/// @brief		How far an outer box-shadow extends past the widget, in layout pixels.
		///				Left, top, right and bottom are stored in the rect sides.
		/// @return		SkRect
		SkRect ShadowOutset();

		SkRect MarginRect();
		SkRect BorderRect();
		SkRect MarginBorderPaddingRect();

		SkScalar MarginBorderPaddingWidth();
		SkScalar MarginBorderPaddingHeight();

		SkRect PaddingRect();

		tBool PointInPadding(SkPoint sPoint);
		tBool PointInMargin(SkPoint sPoint);

		SkRRect* Outer();
		SkRRect* Inner();

	};

}; // end of namespace

#endif
