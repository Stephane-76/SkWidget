//=============================================================================
// SkModal.hpp
/**
 * @page SkModal
 * @par
 * @par Generic modal box declared in XML. Its content is free: any widgets.
 * Hidden where it is declared, it moves under the root and becomes the window
 * modal on Open(), centered; Close(action) puts it back, hidden, so it keeps
 * its state and can be opened again.
 *
 * <modal id="Confirm" class="modal" w="360px" h="180px" escape="cancel" default="ConfirmOk">
 *     <label ... display="top" text="Title"/>
 *     <widget display="bottom" layout="flex" justify-content="flex-end" gap="8px">
 *         <button id="ConfirmCancel" text="Cancel" close="cancel"/>
 *         <button id="ConfirmOk" text="OK" close="ok"/>
 *     </widget>
 *     <label display="client" text="Message"/>
 * </modal>
 *
 * A <button close="action"> closes the enclosing modal with that action.
 * Escape closes with the "escape" attribute (default "cancel", empty: ignored).
 * Enter clicks the "default" button. "focus" names the widget focused on open
 * (default: the default button, else the first focusable).
 *
 * Closing(handler) or an onClosing override decides whether the modal may
 * close for a given action: return false to keep it open (validation).
 * Closed(modal, action) is emitted once it is closed.
 */
//=============================================================================
#ifndef SkModal_hpp
#define SkModal_hpp

#include "SkWidget.hpp"
#include "SkSignal.hpp"

#include <functional>

using namespace SkRoot;

namespace SkUI {

	class tModal : public tWidget {
	public:
		// True lets the modal close. sAction is the button's close attribute.
		typedef std::function<tBool(tModal* sModal, const tString& sAction)> tCloseHandler;
	protected:
		virtual tString InternalClass() override;
		// Default: asks the Closing handler, true when there is none.
		virtual tBool onClosing(const tString& sAction);
	private:
		tWidget*      m_Home;        // Parent in the XML tree while closed
		tDisplay      m_HomeDisplay; // Display in the XML tree, restored on close
		tString       m_EscapeAction;
		tString       m_DefaultId;
		tString       m_FocusId;
		tCloseHandler m_Closing;
		tBool         m_Open;

		// Centered on the root padding rect while open.
		void Center();
		tWidget* InitialFocus();
		// Puts the modal back where it was declared and emits Closed.
		tBool PutBack(const tString& sAction);
	public:
		tSignal<tModal*> Opened;
		// Emitted after the modal is closed, with the action that closed it.
		tSignal<tModal*, tString> Closed;

		tModal();
		tModal(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable);
		virtual ~tModal();

		virtual void ReadXML(tXmlNode* sNode) override;

		// Attributes escape, default and focus.
		void    EscapeAction(tString sAction);
		tString EscapeAction();
		void    DefaultId(tString sId);
		tString DefaultId();
		void    FocusId(tString sId);
		tString FocusId();

		void Closing(tCloseHandler sHandler);

		// "ok" is the conventional accepting action.
		static tBool IsOk(const tString& sAction);

		tBool IsOpen();
		// Parent in the XML tree. Kept while the modal is open on the root.
		tWidget* Home();
		// Moves the modal under the root and opens it. False when the root refuses it.
		tBool Open();
		// Asks onClosing, then closes and emits Closed. False when kept open or not open.
		tBool Close(const tString& sAction);
		// Closes without asking onClosing, with the escape action (or "cancel").
		// A screen uses it when it is about to be hidden.
		tBool Dismiss();

		virtual void  ApplyFormat() override;
		virtual tBool onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) override;
	};

} // end of namespace SkUI

#endif
