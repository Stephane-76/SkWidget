//=============================================================================
// SKWidget ContainerPopUp
/**
 * @page ContainerPopUp
 * @par
 * @par SkContainerPopUp for ContainerPopUp managment
 */
 //=============================================================================
#ifndef SkContainerPopUp_hpp
#define SkContainerPopUp_hpp

#include "SkWidget.hpp"
#include "SkDelegateText.hpp"
#include "SkFormatCss.hpp"

#include <SkApplication.hpp>


using namespace SkRoot;

namespace SkUI {

	// ContainerPopUp Widget =========================================================
	class tContainerPopUp : public tWidget {
	protected:
		virtual tString InternalClass() override;
	private:
	public:
		tContainerPopUp();
		tContainerPopUp(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tContainerPopUp();

		virtual tBool onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
		virtual tBool onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
		virtual tBool onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
	};
} // end of namespace SkUI

#endif


