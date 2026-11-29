//=============================================================================
// SkDelegateText
/**
 * @page SkKDelegateText
 * @par
 * @par SkDelegate Text : for Text operation
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkDelegateText_hpp
#define SkDelegateText_hpp

#define NOMINMAX

#include "SkiaInclude.hpp"

#include <SkTypes.hpp>
#include <SkClass.hpp>
#include <SkFormatCss.hpp>

using namespace SkRoot;
using namespace SkFormat;

namespace SkUI {

	const tString StaticDefaultFontName = "Arial"; 

	class tDelegateText : public tClass {
	private:
		// Format Font Text 
		tFormatCss* m_Format;

		// Font Managment
		sk_sp<SkTypeface> m_TypeFace;

		SkFontStyle 	m_FontStyle;

		SkScalar		m_TextHeight;
		SkScalar		m_TextWidth;
		tSize			m_GlyphCount;
		SkFontMetrics	m_FontMetrics;

		// Format Font
		tFontCss*		m_FontCss;
		tString         m_FontName;
		SkColor			m_FontColor;

		SkScalar		m_Zoom;
		SkRect			m_Rect;

		// Format for text 
		tTextAlign		   m_TextAlign;
		tVerticalTextAlign m_VerticalTextAlign;

		tSharedString	   m_FormatString;

        
	public:
		tDelegateText();
		virtual ~tDelegateText();

		void SetFormat(tFormatCss* sFormat, SkScalar sZoom);

		void SetFont(tString sName);

		void Rect(SkRect sRect);
		SkRect Rect();

		SkPoint ReturnPosition();

		SkScalar FontSize();
		SkScalar TextWidth();
		SkScalar TextHeight();

		void GetTextRunAdvances(tString sString, SkScalar* sCharWidthTable, SkScalar& sSize, SkPaint* sPaint = nullptr);

		void DrawText(SkCanvas* sCanvas, tString sString, SkPaint* sPaint=nullptr);
	};



} // end of namespace SkUI

#endif
