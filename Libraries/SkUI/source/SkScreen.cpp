//=============================================================================
// SkScreen.cpp
/**
 * @page SkScreen
 * @par
 * @par One screen of a multi-screen application. See SkScreen.hpp.
 */
//=============================================================================

#include "../include/SkScreen.hpp"
#include "../include/SkWindow.hpp"
#include "../include/SkScreenManager.hpp"
#include "../include/SkWidgetFactory.hpp"

#include <SkLemonFormatInterface.hpp>

#include <iostream>

using namespace SkFormat;

namespace SkUI {

	tScreen::tScreen(tString sId, tString sXmlPath, tString sXmlScreen) :
		tClass(), m_Id(sId), m_XmlPath(sXmlPath), m_XmlScreen(sXmlScreen), m_Widget(nullptr), m_Attached(false) {}

	tScreen::~tScreen() {
		// An attached subtree belongs to the widget tree, which deletes it.
		if (!m_Attached && (m_Widget != nullptr)) {
			delete(m_Widget);
		}
	}

	tString  tScreen::Id() { return(m_Id); }
	tString  tScreen::XmlPath() { return(m_XmlPath); }
	tString  tScreen::XmlScreen() { return(m_XmlScreen); }
	tWidget* tScreen::Widget() { return(m_Widget); }
	tWindow* tScreen::Window() { return(tWindow::Instance()); }
	tBool    tScreen::Loaded() { return(m_Widget != nullptr); }
	tBool    tScreen::Attached() { return(m_Attached); }

	tWidget* tScreen::CreateWidget() {
		tUnitCss wZero(0, tUnitMetrics::pixels);
		tWidget* wWidget = new tWidget(m_Id, tDisplay::Client, wZero, wZero, wZero, wZero, false);
		wWidget->SubClass("screen");
		return(wWidget);
	}

	void tScreen::onLoad() {}
	void tScreen::onShow() {}
	void tScreen::onHide() {}

	tBool tScreen::Load() {
		if (m_Widget != nullptr) {
			return(true);
		}
		tWidget* wWidget = CreateWidget();
		tString wStyle;
		tBool wRead = m_XmlScreen.empty()
			? tWidgetFactory::ReadXml(wWidget, m_XmlPath)
			: tWidgetFactory::ReadScreen(wWidget, m_XmlPath, m_XmlScreen, wStyle);
		if (!wRead) {
			delete(wWidget);
			return(false);
		}
		// Rules of this screen only: their selectors carry a prefix that only the widgets
		// of the screen look for. They overlay the global rules and the shared style.
		if (!wStyle.empty()) {
			tString wScope = "scr_" + m_Id + "_";
			tLemonFormatInterface wCompiler;
			// The shared variables go first on the same line, so a var() of this style
			// finds them and the line of an error stays the line of the user's text.
			tString wShared = (m_Manager != nullptr) ? m_Manager->Variables() : tString();
			if (wCompiler.Compil((wShared + tWidgetFactory::ScopeStyle(wStyle, wScope)).c_str())) {
				wWidget->ScreenScope(wScope);
			} else {
				std::cerr << "SkUI: style of screen " << m_Id << ": " << wCompiler.ErrorWithDetail() << std::endl;
			}
		}
		m_Widget = wWidget;
		onLoad();
		return(true);
	}

	tBool tScreen::Attach(tWidget* sParent) {
		if ((sParent == nullptr) || m_Attached || !Load()) {
			return(false);
		}
		if (!sParent->AddChildren(m_Widget)) {
			return(false);
		}
		m_Attached = true;
		return(true);
	}

	tBool tScreen::Detach() {
		if (!m_Attached) {
			return(false);
		}
		tWidget* wParent = m_Widget->Parent();
		if ((wParent != nullptr) && !wParent->DeleteChildren(m_Widget)) {
			return(false);
		}
		// Hidden widgets must not keep ticking. The next Show lays them out again.
		m_Widget->ReleaseTimers();
		m_Attached = false;
		return(true);
	}

} // end of namespace SkUI
