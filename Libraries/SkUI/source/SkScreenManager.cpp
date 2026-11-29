//=============================================================================
// SkScreenManager.cpp
/**
 * @page SkScreenManager
 * @par
 * @par Shows one tScreen at a time inside a content widget. See SkScreenManager.hpp.
 */
//=============================================================================

#include "../include/SkScreenManager.hpp"
#include "../include/SkMenu.hpp"
#include "../include/SkModal.hpp"
#include "../include/SkWidgetFactory.hpp"
#include "../include/SkWindow.hpp"

#include <SkFile.hpp>
#include <SkLemonFormatInterface.hpp>

#include <iostream>

using namespace SkFormat;

namespace SkUI {

	tScreenManager::tScreenManager(tWidget* sContent) : tClass(), m_Content(sContent), m_Current(nullptr) {}

	tScreenManager::~tScreenManager() {
		// The shown screen leaves its subtree to the widget tree (see ~tScreen).
		for (auto wScreen : m_ScreenVector) {
			delete(wScreen);
		}
	}

	tWidget* tScreenManager::Content() { return(m_Content); }
	void tScreenManager::Content(tWidget* sContent) { m_Content = sContent; }

	tBool tScreenManager::LoadCss(const tString& sPath) {
		tFile wFile(sPath);
		if (!wFile.Exist()) {
			std::cerr << "SkUI: CSS not found " << sPath << std::endl;
			return(false);
		}
		tString wCss = wFile.LoadString();
		tLemonFormatInterface wCompiler;
		if (!wCompiler.Compil(wCss.c_str())) {
			std::cerr << "SkUI: CSS parse failed " << sPath << std::endl;
			return(false);
		}
		ShareVariables(wCss);
		return(true);
	}
	tScreen* tScreenManager::Current() { return(m_Current); }

	tScreen* tScreenManager::Screen(tString sId) {
		for (auto wScreen : m_ScreenVector) {
			if (wScreen->Id() == sId) {
				return(wScreen);
			}
		}
		return(nullptr);
	}

	tBool tScreenManager::Add(tScreen* sScreen) {
		if ((sScreen == nullptr) || (Screen(sScreen->Id()) != nullptr)) {
			return(false);
		}
		m_ScreenVector.push_back(sScreen);
		sScreen->m_Manager = this;
		// A screen asks for another one by id; the manager does the switch.
		sScreen->Navigate.Connect([this](tScreen*, tString sId) {
			Show(sId);
		});
		return(true);
	}

	void tScreenManager::ShareVariables(const tString& sCss) {
		m_Variables += tLemonFormatInterface::CustomPropertiesBlock(sCss.c_str());
	}

	tString tScreenManager::Variables() { return(m_Variables); }

	tInt tScreenManager::AddXml(const tString& sPath) {
		std::vector<tString> wIds;
		tString wShared;
		if (!tWidgetFactory::ListScreens(sPath, wIds, wShared)) {
			return(-1);
		}
		// The shared style is global: every screen reads it like app.css.
		if (!wShared.empty()) {
			ShareVariables(wShared);
			tLemonFormatInterface wCompiler;
			if (!wCompiler.Compil(wShared.c_str())) {
				std::cerr << "SkUI: shared style of " << sPath << ": " << wCompiler.ErrorWithDetail() << std::endl;
			}
		}
		tInt wAdded = 0;
		for (const tString& wId : wIds) {
			if (Screen(wId) != nullptr) {
				continue;
			}
			if (Add(new tScreen(wId, sPath, wId))) {
				wAdded++;
			}
		}
		return(wAdded);
	}

	tBool tScreenManager::Show(tString sId) {
		tScreen* wScreen = Screen(sId);
		if (wScreen == nullptr) {
			std::cerr << "SkUI: unknown screen " << sId << std::endl;
			return(false);
		}
		return(Show(wScreen));
	}

	void tScreenManager::DismissOverlay(tScreen* sScreen) {
		tWindow* wWindow = tWindow::Instance();
		tWidget* wRoot = sScreen->Widget();
		if ((wWindow == nullptr) || (wRoot == nullptr)) {
			return;
		}
		for (;;) {
			tWidget* wTop = wWindow->Modal();
			if (wTop == nullptr) {
				return;
			}
			// A popup menu sits on the root and would outlive the screen that opened it.
			if (dynamic_cast<tMenu*>(wTop) != nullptr) {
				if (!wWindow->CloseModal()) {
					return;
				}
				continue;
			}
			tModal* wModal = dynamic_cast<tModal*>(wTop);
			if (wModal == nullptr) {
				return;
			}
			tWidget* wHome = wModal->Home();
			tBool wInside = (wHome == wRoot) || tWindow::IsAncestor(wRoot, wHome);
			if ((wHome == nullptr) || !wInside) {
				return;
			}
			if (!wModal->Dismiss()) {
				return;
			}
		}
	}

	void tScreenManager::LeaveScreen(tScreen* sOld, tScreen* sNew) {
		tWindow* wWindow = tWindow::Instance();
		tWidget* wOld = sOld->Widget();
		// Both subtrees are attached here, so the old focus is told it loses
		// the focus and returns to its resting style before it disappears.
		tWidget* wFocus = wWindow->Focus();
		if ((wFocus != nullptr) && ((wFocus == wOld) || tWindow::IsAncestor(wOld, wFocus))) {
			tWidget* wNewFocus = sNew->Widget()->NextFocusInTree(nullptr, 1);
			wWindow->Focus(wNewFocus);
		}
		tWidget* wHover = wWindow->Hover();
		if ((wHover != nullptr) && ((wHover == wOld) || tWindow::IsAncestor(wOld, wHover))) {
			wWindow->Hover(nullptr);
		}
		tWidget* wCapture = wWindow->Capture();
		if ((wCapture != nullptr) && ((wCapture == wOld) || tWindow::IsAncestor(wOld, wCapture))) {
			wWindow->Capture(nullptr);
		}
	}

	tBool tScreenManager::Show(tScreen* sScreen) {
		if ((sScreen == nullptr) || (m_Content == nullptr)) {
			return(false);
		}
		if (sScreen == m_Current) {
			return(true);
		}
		if (!sScreen->Attach(m_Content)) {
			return(false);
		}
		// Lay the newcomer out in the content area before it takes the focus,
		// so the focused widget is scrolled into view with real coordinates.
		m_Content->ApplyFormat();
		tScreen* wOld = m_Current;
		if (wOld != nullptr) {
			// Put the modal back while its home is still in the tree.
			DismissOverlay(wOld);
			LeaveScreen(wOld, sScreen);
			wOld->onHide();
			wOld->Detach();
		}  else {
			tWindow* wWindow = tWindow::Instance();
			if (wWindow->Focus() == nullptr) {
				wWindow->Focus(sScreen->Widget()->NextFocusInTree(nullptr, 1));
			}
		}
		m_Current = sScreen;
		m_Content->Invalidate();
		sScreen->onShow();
		ScreenChanged.Emit(sScreen);
		return(true);
	}

} // end of namespace SkUI
