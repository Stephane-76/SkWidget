
//=============================================================================
// SKWidget Cursor
/**
 * @page SkCursor
 * @par
 * @par SkCursor for modify Text
 */
 //! Class ancestor of all classes
//=============================================================================
#ifndef SkCursor_hpp
#define SkCursor_hpp

#include "SkWidget.hpp"

using namespace SkRoot;

namespace SkUI {

	class tCursor : public tWidget {
	private:
		tInt m_FlipFlap;
		SkColor m_Color;
	public:
		tCursor();
		virtual ~tCursor();
			
		void Black();

		void FlipFlap();

		void onPaint(SkCanvas* sCanvas) override;

		void onTimer() override;

		tBool onMouseDown(SkScalar sX, SkScalar sY, skui::ModifierKey sKey) override;
		tBool onMouseMove(SkScalar sX, SkScalar sY, skui::ModifierKey sKey) override;
		tBool onMouseUp(SkScalar sX, SkScalar sY, skui::ModifierKey sKey) override;
	};



} // end of namespace SkUI

#endif


