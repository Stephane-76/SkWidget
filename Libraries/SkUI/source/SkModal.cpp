//=============================================================================
// SkModal.cpp
/**
 * @page SkModal
 * @par
 * @par Generic modal box declared in XML. See SkModal.hpp.
 */
//=============================================================================

#include "../include/SkModal.hpp"
#include "../include/SkButton.hpp"
#include "../include/SkWindow.hpp"

namespace SkUI {

	tModal::tModal() : tWidget(),
		m_Home(nullptr), m_HomeDisplay(tDisplay::Absolute), m_EscapeAction("cancel"), m_DefaultId(), m_FocusId(), m_Closing(), m_Open(false) {
		Movable(false);
		Visible(false);
	}

	tModal::tModal(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable) :
		tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidth, sUnitHeight, sFocusable),
		m_Home(nullptr), m_HomeDisplay(sDisplay), m_EscapeAction("cancel"), m_DefaultId(), m_FocusId(), m_Closing(), m_Open(false) {
		Movable(false);
		Visible(false);
	}

	tModal::~tModal() {}

	tString tModal::InternalClass() { return("modal"); }

	void tModal::ReadXML(tXmlNode* sNode) {
		tWidget::ReadXML(sNode);
		if (sNode->Attribute("escape") != nullptr) {
			EscapeAction(sNode->AttributeString("escape"));
		}
		DefaultId(sNode->AttributeString("default"));
		FocusId(sNode->AttributeString("focus"));
		// Declared hidden whatever the XML says: Open() shows it.
		Visible(false);
	}

	void    tModal::EscapeAction(tString sAction) { m_EscapeAction = sAction; }
	tString tModal::EscapeAction() { return(m_EscapeAction); }
	void    tModal::DefaultId(tString sId) { m_DefaultId = sId; }
	tString tModal::DefaultId() { return(m_DefaultId); }
	void    tModal::FocusId(tString sId) { m_FocusId = sId; }
	tString tModal::FocusId() { return(m_FocusId); }

	void tModal::Closing(tCloseHandler sHandler) { m_Closing = sHandler; }

	tBool tModal::IsOk(const tString& sAction) { return(sAction == "ok"); }

	tBool tModal::IsOpen() { return(m_Open); }

	tWidget* tModal::Home() { return(m_Home); }

	tBool tModal::onClosing(const tString& sAction) {
		if (m_Closing) {
			return(m_Closing(this, sAction));
		}
		return(true);
	}

	tWidget* tModal::InitialFocus() {
		tWidget* wFocus = nullptr;
		if (m_FocusId != "") {
			wFocus = Find(m_FocusId);
		}
		if ((wFocus == nullptr) && (m_DefaultId != "")) {
			wFocus = Find(m_DefaultId);
		}
		if ((wFocus == nullptr) || !wFocus->Focusable()) {
			wFocus = NextFocusInTree(nullptr, 1);
		}
		return(wFocus);
	}

	tBool tModal::Open() {
		if (m_Open) {
			return(true);
		}
		tWindow* wWindow = Window();
		// Leave the XML tree for the root; the way back is kept for Close.
		m_Home = Parent();
		m_HomeDisplay = Display();
		if (m_Home != nullptr) {
			m_Home->DeleteChildren(this);
		}
		Visible(true);
		Display(tDisplay::Absolute);
		// Before OpenModal: its ApplyFormat centers only while m_Open.
		m_Open = true;
		if (!wWindow->OpenModal(this)) {
			m_Open = false;
			Visible(false);
			Display(m_HomeDisplay);
			if (m_Home != nullptr) {
				m_Home->AddChildren(this);
			}
			return(false);
		}
		// OpenModal focused the frame when it is focusable; a child is better.
		tWidget* wFocus = InitialFocus();
		if (wFocus != nullptr) {
			wWindow->Focus(wFocus);
		}
		Opened.Emit(this);
		Invalidate();
		return(true);
	}

	tBool tModal::PutBack(const tString& sAction) {
		tWindow* wWindow = Window();
		if (wWindow->Modal() != this) {
			return(false);
		}
		// Not deleted by the window: the modal goes back where it was declared.
		wWindow->CloseModal(false);
		m_Open = false;
		Visible(false);
		Display(m_HomeDisplay);
		if (m_Home != nullptr) {
			m_Home->AddChildren(this);
		}
		Closed.Emit(this, sAction);
		wWindow->Invalidate();
		return(true);
	}

	tBool tModal::Close(const tString& sAction) {
		if (!m_Open) {
			return(false);
		}
		if (!onClosing(sAction)) {
			return(false);
		}
		return(PutBack(sAction));
	}

	tBool tModal::Dismiss() {
		if (!m_Open) {
			return(false);
		}
		tString wAction = (m_EscapeAction != "") ? m_EscapeAction : tString("cancel");
		return(PutBack(wAction));
	}

	void tModal::Center() {
		tWidget* wRoot = Window()->Root();
		if (wRoot == nullptr) {
			return;
		}
		// Root padding rect and m_Size are both in zoomed pixels.
		SkRect wRect = wRoot->PaddingRect();
		SkPoint wSize = Size();
		Position(SkPoint{ wRect.fLeft + (wRect.width() - wSize.fX) / 2, wRect.fTop + (wRect.height() - wSize.fY) / 2 });
	}

	void tModal::ApplyFormat() {
		// Absolute child of the root while open: the root leaves the position
		// to us, so a window resize keeps the modal centered.
		if (m_Open) {
			Center();
		}
		tWidget::ApplyFormat();
	}

	tBool tModal::onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) {
		if ((sState != skui::InputState::kDown) || !m_Open) {
			return(false);
		}
		switch (sKey) {
		case skui::Key::kEscape: {
			if (m_EscapeAction == "") {
				return(false);
			}
			Close(m_EscapeAction);
			return(true);
		}
		case skui::Key::kOK: {
			// Reaches the modal only when the focused widget ignored Enter.
			if (m_DefaultId == "") {
				return(false);
			}
			tButton* wDefault = dynamic_cast<tButton*>(Find(m_DefaultId));
			if (wDefault == nullptr) {
				return(false);
			}
			wDefault->Click();
			return(true);
		}
		default:
			break;
		}
		return(false);
	}

} // end of namespace SkUI
