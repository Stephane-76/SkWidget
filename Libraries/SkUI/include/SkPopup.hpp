//=============================================================================
// SkPopup.hpp
/**
 * @page SkPopup
 * @par
 * @par Anchored modal declared in XML: a tModal placed under the widget that
 * opens it instead of being centered, and closed by a click outside. The
 * content is free (calendar, color picker, form...). Everything else comes
 * from tModal: close="action" buttons, escape, default, focus, Closing, Closed.
 *
 * As a <button> child the popup opens on click, like a <menu>:
 * <button id="Date" text="Date">
 *     <popup id="DatePopup" class="popup" w="240px" h="220px" outside="cancel">
 *         <calendar id="DateCalendar" display="client"/>
 *     </popup>
 * </button>
 *
 * Declared elsewhere, a button refers to it with popup="DatePopup".
 * "outside" is the action of a click outside (default "cancel", empty: ignored).
 */
//=============================================================================
#ifndef SkPopup_hpp
#define SkPopup_hpp

#include "SkModal.hpp"

using namespace SkRoot;

namespace SkUI {

	class tPopup : public tModal {
	protected:
		virtual tString InternalClass() override;
	private:
		tWidget* m_Anchor;
		tString  m_OutsideAction;

		// Under the anchor, above it when the bottom lacks room, clamped to the root.
		void Place();
		void ForgetAnchorOnClose();
	public:
		tPopup();
		tPopup(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tPopup();

		virtual void ReadXML(tXmlNode* sNode) override;

		void    OutsideAction(tString sAction);
		tString OutsideAction();
		tWidget* Anchor();

		// Opens under sAnchor. Without anchor the popup opens centered, like a modal.
		using tModal::Open;
		tBool Open(tWidget* sAnchor);

		virtual void  ApplyFormat() override;
		// A press outside the popup closes it with the outside action.
		virtual tBool onMouseDown(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) override;
	};

} // end of namespace SkUI

#endif
