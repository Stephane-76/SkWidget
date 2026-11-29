//=============================================================================
// SkGroup
/**
 * @page SkGroup
 * @par
 * @par Container that shares the focus and hover styles with its children.
 */
//=============================================================================
#include "../include/SkGroup.hpp"
#include "../include/SkWindow.hpp"

namespace SkUI {

    tGroup::tGroup() : tWidget(), m_FocusWithin(false), m_HoverWithin(false) {}

    tGroup::tGroup(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) :
        tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable), m_FocusWithin(false), m_HoverWithin(false) {}

    tGroup::~tGroup() {}

    tString tGroup::InternalClass() { return("group"); }

    tBool tGroup::FocusWithin() { return(m_FocusWithin); }
    tBool tGroup::HoverWithin() { return(m_HoverWithin); }

    tString tGroup::StateFormat() {
        if (m_FocusWithin) {
            return("focus");
        }
        if (m_HoverWithin) {
            return("hover");
        }
        return(RestingFormat());
    }

    tString tGroup::ChildRestingFormat() {
        if (m_FocusWithin) {
            return("focus");
        }
        if (m_HoverWithin) {
            return("hover");
        }
        return(tWidget::ChildRestingFormat());
    }

    void tGroup::Refresh() {
        // The frame itself: .group:focus / .group:hover when the rule exists.
        ApplyFormat(StateFormat());
        RefreshRestingFormat();
    }

    void tGroup::onFocusWithin(tBool sWithin) {
        if (sWithin == m_FocusWithin) {
            return;
        }
        m_FocusWithin = sWithin;
        Refresh();
    }

    void tGroup::onHoverWithin(tBool sWithin) {
        if (sWithin == m_HoverWithin) {
            return;
        }
        m_HoverWithin = sWithin;
        Refresh();
    }

} // end of namespace SkUI
