//=============================================================================
// SkScroll Element Scroll
/**
 * @page SkScroll
 * @par
 * @par SkScroll defines view with scroll
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkScroll_hpp
#define SkScroll_hpp

#include "SkScrollView.hpp"
#include "SkScrollBar.hpp"

namespace SkUI {

	class tScroll : public tWidget {
	protected:
		//! Widget for Draw element
		tScrollView* m_ScrollView;

		//! Widget Vertical ScrollBar
		tScrollBar*  m_VertScrollBar;
		//! Widget Horizontal ScrollBar
		tScrollBar*  m_HorzScrollBar;

		virtual tString InternalClass() override;

	private:
	public:
		tScroll();
		tScroll(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);

		virtual ~tScroll();

		tScrollView* ScrollView();
	};
}
#endif

