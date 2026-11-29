//=============================================================================
// SKPanelTop Control element at the top of the window
/**
 * @page SkSVG
 * @par
 * @par SkWidget defines Control element at the top of the window
 */
//=============================================================================
#ifndef SkPanelTop_hpp
#define SkPanelTop_hpp

#include "SkWidget.hpp"
#include "SkButton.hpp"
#include "SkWindow.hpp"


using namespace SkRoot;

namespace SkUI {

	// List Box Item ==========================================================
	class tPanelTop : public tWidget {
	protected:
		virtual tString InternalClass() override;
	public:
		tPanelTop();
		tPanelTop(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tPanelTop();

		virtual void ApplyFormat() override;

		virtual tBool onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
		virtual tBool onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
		virtual tBool onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
	};
};

#endif