//=============================================================================
// SkScreen.hpp
/**
 * @page SkScreen
 * @par
 * @par One screen of a multi-screen application: a widget subtree read from
 * its own XML file, attached to and detached from a content area by
 * tScreenManager. Subclass it to connect the widgets (onLoad) and to react
 * when it becomes visible (onShow / onHide). A screen with no code of its own
 * can be used as is.
 */
//=============================================================================
#ifndef SkScreen_hpp
#define SkScreen_hpp

#include "SkWidget.hpp"
#include "SkSignal.hpp"

using namespace SkRoot;

namespace SkUI {

	class tWindow;
	class tScreenManager;

	class tScreen : tClass {
		friend class tScreenManager;
	private:
		tString  m_Id;
		tString  m_XmlPath;
		// Id of the <screen> to read inside m_XmlPath. Empty: the whole file is the screen.
		tString  m_XmlScreen;
		// Root of the screen subtree. Owned here while detached, by the widget
		// tree while attached.
		tWidget* m_Widget;
		tBool    m_Attached;
		// Set by tScreenManager::Add. Gives the variables shared with the style of the screen.
		tScreenManager* m_Manager = nullptr;
	protected:
		// Container that receives the XML children. The default is a client
		// <widget> with the screen id and the "screen" class.
		virtual tWidget* CreateWidget();
		// Called once, after the XML is read: connect the widgets here.
		virtual void onLoad();
		// Called each time the manager attaches / detaches the screen.
		virtual void onShow();
		virtual void onHide();
	public:
		// Emitted by a screen that wants another one shown. The manager connects it.
		tSignal<tScreen*, tString> Navigate;

		// sXmlScreen: id of a <screen> of a multi-screen file (see tWidgetFactory::ListScreens).
		// Empty, the whole file is the screen. Its <style> is scoped to this screen.
		tScreen(tString sId, tString sXmlPath, tString sXmlScreen = "");
		virtual ~tScreen();

		tString  Id();
		tString  XmlPath();
		tString  XmlScreen();
		tWidget* Widget();
		tWindow* Window();
		tBool    Loaded();
		tBool    Attached();

		// Builds the subtree from the XML, once. False when the file is missing.
		tBool Load();
		// Lookup inside this screen only, so two screens may reuse the same ids.
		template <class tType>
		tType* Find(tString sId) {
			if (m_Widget == nullptr) {
				return nullptr;
			}
			return dynamic_cast<tType*>(m_Widget->Find(sId));
		}

		// Loads if needed, then adds the subtree to sParent. No layout is done.
		tBool Attach(tWidget* sParent);
		// Removes the subtree from its parent; the screen keeps it for the next Attach.
		tBool Detach();
	};

} // end of namespace SkUI

#endif
