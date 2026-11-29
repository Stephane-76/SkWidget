//=============================================================================
// SKWidget ContainerPopUp
/**
 * @page SkContainerPopUp
 * @par
 * @par SkContainerPopUp  for List of string
 */
 //! Class ancestor of all classes
//=============================================================================

#include "../include/SkContainerPopUp.hpp"
#include "../include/SkWindow.hpp"


namespace SkUI {

 
    // ContainerPopUp Widget =========================================================
    tContainerPopUp::tContainerPopUp() : tWidget() {}

    tContainerPopUp::tContainerPopUp(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) :
        SkUI::tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable) {}

    tContainerPopUp::~tContainerPopUp() {
    }

    tString tContainerPopUp::InternalClass() { return("container_popup"); }


    tBool tContainerPopUp::onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        tWidget::onMouseDown(sX, sY, sModifierKey);
        SkRect wRect = PaddingRect();
        if ((sX >= wRect.fLeft) && ((sY >= wRect.fTop)) && ((sX <= wRect.fRight) && (sY <= wRect.fBottom))) {
            // In Windows
            return(true);
        }
        /* Close Modal */
        Window()->CloseModal();
        return(false);
    }
    tBool tContainerPopUp::onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        tWidget::onMouseMove(sX, sY, sModifierKey);
        return(true);
    };

    tBool tContainerPopUp::onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        Window()->Capture(nullptr);
        return(true);
    }



}; // end of namsspace SkUI
