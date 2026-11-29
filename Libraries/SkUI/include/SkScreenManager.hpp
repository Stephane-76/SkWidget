//=============================================================================
// SkScreenManager.hpp
/**
 * @page SkScreenManager
 * @par
 * @par Owns the screens of an application and shows one at a time inside a
 * content widget (usually a client area of the window shell). Screens are read
 * from their XML the first time they are shown and kept alive while hidden, so
 * their state survives a round trip.
 */
//=============================================================================
#ifndef SkScreenManager_hpp
#define SkScreenManager_hpp

#include "SkScreen.hpp"

#include <vector>

using namespace SkRoot;

namespace SkUI {

	class tScreenManager : tClass {
	private:
		tWidget*              m_Content;
		std::vector<tScreen*> m_ScreenVector;   // Owned
		tScreen*              m_Current;
		tString               m_Variables;

		// Moves focus, hover and capture out of the screen about to be hidden.
		void LeaveScreen(tScreen* sOld, tScreen* sNew);
		// Closes a popup menu, and puts back a modal declared in this screen.
		void DismissOverlay(tScreen* sScreen);
	public:
		// Emitted after a new screen is in place and laid out.
		tSignal<tScreen*> ScreenChanged;

		tScreenManager(tWidget* sContent);
		~tScreenManager();

		tWidget* Content();
		// The manager may be built first (to load the CSS) and given its content area once
		// the shell that holds it is read. Show needs it.
		void Content(tWidget* sContent);
		tScreen* Current();
		tScreen* Screen(tString sId);

		// Takes ownership. Duplicated ids are refused. The XML is read on first Show.
		tBool Add(tScreen* sScreen);
		// Multi-screen file: compiles its shared <style> once, then adds a plain tScreen for
		// each <screen>. A screen already added (a subclass built with the same id and
		// tScreen(id, path, id)) is kept. Returns the number of screens added by this call,
		// or -1 when the file cannot be read.
		tInt AddXml(const tString& sPath);
		// Compiles a CSS file into the format pool, like app.css, and shares its custom
		// properties (--name) with the <style> of the screens. False when the file is
		// missing or has an error. Call it before the screens are loaded.
		tBool LoadCss(const tString& sPath);
		// The same sharing for a text compiled elsewhere. AddXml does it for the shared
		// <style> of its file. A later --name replaces an earlier one.
		void ShareVariables(const tString& sCss);
		// The shared variables, as a ":root{...}" block (empty when there are none).
		tString Variables();
		// Attaches the screen to the content area and detaches the current one.
		tBool Show(tString sId);
		tBool Show(tScreen* sScreen);
	};

} // end of namespace SkUI

#endif
