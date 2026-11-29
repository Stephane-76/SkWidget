//=============================================================================
// SkGroup
/**
 * @page SkGroup
 * @par
 * @par Container that styles its children as one. When the focus is on any
 * descendant, the group and every child with a :focus rule take their :focus
 * style; the same goes for :hover while the pointer is over the group. Focus
 * wins over hover. Everything returns to the base style when both leave.
 * Not focusable itself. Tab moves through its children in document order.
 */
//=============================================================================
#ifndef SkGroup_hpp
#define SkGroup_hpp

#include "SkWidget.hpp"

using namespace SkRoot;

namespace SkUI {

	class tGroup : public tWidget {
	protected:
		virtual tString InternalClass() override;
	private:
		tBool			m_FocusWithin;
		tBool			m_HoverWithin;

		// Pseudo-class of the group state: "focus", "hover" or the resting one.
		tString StateFormat();
		// Restyles the frame and every child after a state change.
		void Refresh();
	public:
		tGroup();
		tGroup(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tGroup();

		tBool FocusWithin();
		tBool HoverWithin();

		void onFocusWithin(tBool sWithin) override;
		void onHoverWithin(tBool sWithin) override;
		tString ChildRestingFormat() override;
	};

} // end of namespace SkUI

#endif
