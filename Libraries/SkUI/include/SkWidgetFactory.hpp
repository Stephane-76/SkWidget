//=============================================================================
// SkWidgetFactory.hpp
// Tag name (InternalClass) to a function that builds a new widget.
//=============================================================================
#ifndef SKWIDGETFACTORY_HPP
#define SKWIDGETFACTORY_HPP

#include "SkWidget.hpp"

#include <vector>

namespace SkUI {

	class tWidgetFactory {
		public:
			typedef tWidget* (*tCreate)();

			static void RegisterWidget(tString sClass, tCreate sCreate);
			// Built-in tags. Call once before reading XML.
			static void RegisterWidgets();

			static tWidget* CreateWidget(tString sClass);

			// Builds one widget and lets ReadXML fill it.
			static tWidget* ReadWidget(tXmlNode* sNode);
			// Reads a <Window> file and adds its children to sParent. No layout:
			// the caller formats when the subtree is in place (see tScreen).
			static tBool ReadXml(tWidget* sParent, const tString& sPath);

			// Multi-screen file. <Window> holds an optional shared <style> and one
			// <screen id="..."> per screen, each with its own optional <style> and its widgets.
			// A file whose <Window> holds widgets directly has no screen and stays a ReadXml file.
			// Ids are unique inside a screen: two screens may reuse the same ids.
			//
			// Ids of the screens, in file order, and the text of the shared <style> (empty
			// when there is none). False when the file is missing or is not XML.
			static tBool ListScreens(const tString& sPath, std::vector<tString>& sIds, tString& sSharedStyle);
			// Adds the widgets of <screen id=sScreenId> to sParent. sStyle gets the text of the
			// <style> of that screen (empty when it has none). False when the screen is missing.
			static tBool ReadScreen(tWidget* sParent, const tString& sPath, const tString& sScreenId, tString& sStyle);
			// CSS text with sScope in front of every class and id of every selector, so the
			// rules reach the widgets of one screen (see tWidget::ScreenScope). The first
			// ".name" of a selector is the class, the next ones are items (".list.item")
			// and keep their name. Bodies, strings and comments are copied as they are, and
			// the line ends do not move, so the line of a syntax error stays the user's line.
			static tString ScopeStyle(const tString& sCss, const tString& sScope);
			// ReadXml into sRoot, then sizes the window and lays the tree out.
			static tBool LoadXml(tWidget* sRoot, const tString& sPath);
	};

}

#endif
