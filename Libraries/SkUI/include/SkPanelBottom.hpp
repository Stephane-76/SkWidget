//=============================================================================
// SKPanelTop Control element at the bottom of the window (change size).
/**
 * @page SkSVG
 * @par
 * @par SkWidget defines Control element at the top of the window (change size).
 */
 //=============================================================================
#ifndef SkPanelBottom_hpp
#define SkPanelBottom_hpp


#include "SkWidget.hpp"
#include "SkWindow.hpp"


using namespace SkRoot;

namespace SkUI {

	// List Box Item ==========================================================
	class tPanelBottom : public tWidget {
	protected:
		virtual tString InternalClass() override;
	private:
	public:
		tPanelBottom();
		tPanelBottom(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tPanelBottom();

		virtual tBool onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
		virtual tBool onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
		virtual tBool onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
	};
};



#endif