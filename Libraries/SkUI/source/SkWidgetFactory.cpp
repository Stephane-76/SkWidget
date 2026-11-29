//=============================================================================
// SkWidgetFactory.cpp
//=============================================================================
#include "SkWidgetFactory.hpp"

#include "SkButton.hpp"
#include "SkCalendar.hpp"
#include "SkCheck.hpp"
#include "SkClock.hpp"
#include "SkColorPicker.hpp"
#include "SkComboBox.hpp"
#include "SkFontBox.hpp"
#include "SkGroup.hpp"
#include "SkLabel.hpp"
#include "SkListBox.hpp"
#include "SkMenu.hpp"
#include "SkModal.hpp"
#include "SkPopup.hpp"
#include "SkRadio.hpp"
#include "SkSVG.hpp"
#include "SkScrollView.hpp"
#include "SkSlider.hpp"
#include "SkSplitter.hpp"
#include "SkSwitch.hpp"
#include "SkTab.hpp"
#include "SkTextEditor.hpp"
#include "SkToggleButton.hpp"
#include "SkTreeView.hpp"
#include "SkXmlNode.hpp"

#include <SkFile.hpp>

#include <algorithm>
#include <iostream>
#include <map>

namespace SkUI {

	namespace {

		std::map<tString, tWidgetFactory::tCreate>& Creators() {
			static std::map<tString, tWidgetFactory::tCreate> wCreators;
			return wCreators;
		}

		// Geometry stays empty. The XML reader fills id, display, and units afterwards.
		tUnitCss EmptyUnit() {
			return tUnitCss();
		}

	}

	void tWidgetFactory::RegisterWidget(tString sClass, tCreate sCreate) {
		Creators()[sClass] = sCreate;
	}

	void tWidgetFactory::RegisterWidgets() {
        RegisterWidget("widget", []() -> tWidget* {
			return new tWidget("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), false);
		});
		RegisterWidget("group", []() -> tWidget* {
			return new tGroup("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), false);
		});
		RegisterWidget("label", []() -> tWidget* {
			return new tLabel("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), false);
		});
		RegisterWidget("menuapp", []() -> tWidget* {
			return new tMenuApp("", tDisplay::Left, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		RegisterWidget("button", []() -> tWidget* {
			return new tButton("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		RegisterWidget("combobox", []() -> tWidget* {
			return new tComboBox("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		RegisterWidget("fontlistbox", []() -> tWidget* {
			return new tFontListBox("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		RegisterWidget("fontcombobox", []() -> tWidget* {
			return new tFontComboBox("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		RegisterWidget("svg", []() -> tWidget* {
			return new tSVG("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		RegisterWidget("editor", []() -> tWidget* {
			return new tTextEditor("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		RegisterWidget("check", []() -> tWidget* {
			return new tCheck("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		RegisterWidget("radio", []() -> tWidget* {
			return new tRadio("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		RegisterWidget("switch", []() -> tWidget* {
			return new tSwitch("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		// Stays pressed. checked="true" starts on. :active is the latched look.
		RegisterWidget("togglebutton", []() -> tWidget* {
			return new tToggleButton("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		// One page. The parent tabcontrol shows a single page at a time.
		// "tab" is the tag of existing files. InternalClass() is "tabpage", so a
		// save writes that name: both build the same page.
		RegisterWidget("tab", []() -> tWidget* {
			return new tTab("", tDisplay::Client, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), false);
		});
		RegisterWidget("tabpage", []() -> tWidget* {
			return new tTab("", tDisplay::Client, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), false);
		});
		RegisterWidget("tabcontrol", []() -> tWidget* {
			return new tTabControl("", tDisplay::Client, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), false);
		});
		RegisterWidget("listbox", []() -> tWidget* {
			return new tListBox("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		// Items in a hierarchy: an <item> may hold other <item> elements.
		RegisterWidget("treeview", []() -> tWidget* {
			return new tTreeView("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		RegisterWidget("calendar", []() -> tWidget* {
			return new tCalendar("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		RegisterWidget("color_picker", []() -> tWidget* {
			return new tColorPicker("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		RegisterWidget("clock", []() -> tWidget* {
			return new tClock("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), false);
		});
		RegisterWidget("slider", []() -> tWidget* {
			return new tSlider("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		// Drag bar in the dock flow: resizes the previous sibling (or target="id").
		RegisterWidget("splitter", []() -> tWidget* {
			return new tSplitter("", tDisplay::Left, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), false);
		});
		RegisterWidget("scroll_view", []() -> tWidget* {
			return new tScrollView("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		RegisterWidget("scrollview", []() -> tWidget* {
			return new tScrollView("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
		// Hidden where declared, shown centered as the window modal by Open().
		RegisterWidget("modal", []() -> tWidget* {
			return new tModal("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), false);
		});
		// Anchored modal. As a <button> child it opens under the button on click.
		RegisterWidget("popup", []() -> tWidget* {
			return new tPopup("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), false);
		});
		// Inline menu. As a <button> child it is read by the button instead.
		RegisterWidget("menu", []() -> tWidget* {
			return new tMenu("", tDisplay::Absolute, EmptyUnit(), EmptyUnit(), EmptyUnit(), EmptyUnit(), true);
		});
	}

	tWidget* tWidgetFactory::CreateWidget(tString sClass) {
		std::map<tString, tCreate>::iterator wFound = Creators().find(sClass);
		if (wFound == Creators().end()) {
			return nullptr;
		}
		return wFound->second();
	}

	tWidget* tWidgetFactory::ReadWidget(tXmlNode* sNode) {
		tWidget* wWidget = CreateWidget(sNode->Name());
		if (wWidget == nullptr) {
			std::cerr << "SkUI: unknown widget <" << sNode->Name() << ">" << std::endl;
			return nullptr;
		}
		wWidget->ReadXML(sNode);
		return wWidget;
	}

	namespace {

		// Reads the file and gives its <Window>. The document owns the nodes: keep it alive.
		tXmlNode* OpenWindow(tXmlDocument& sDocument, const tString& sPath) {
			tFile wFile(sPath);
			if (!wFile.Exist()) {
				std::cerr << "SkUI: XML not found " << sPath << std::endl;
				return nullptr;
			}
			if (!sDocument.Parse(wFile.LoadString())) {
				return nullptr;
			}
			tXmlNode* wWindow = sDocument.Root("Window");
			if (wWindow == nullptr) {
				std::cerr << "SkUI: <Window> is missing in " << sPath << std::endl;
			}
			return wWindow;
		}

		// The children of sNode that are widgets go to sParent. <style> is CSS text and
		// <screen> belongs to a multi-screen file: neither is a widget.
		void AddWidgets(tWidget* sParent, tXmlNode* sNode) {
			for (tXmlNode* wChild = sNode->FirstChild(); wChild != nullptr; wChild = wChild->Next()) {
				if ((wChild->Name() == "style") || (wChild->Name() == "screen")) {
					continue;
				}
				tWidget* wMade = tWidgetFactory::ReadWidget(wChild);
				if (wMade != nullptr) {
					sParent->AddChildren(wMade);
				}
			}
		}

		tBool IsIdentChar(tChar sChar) {
			return ((sChar >= 'a') && (sChar <= 'z')) || ((sChar >= 'A') && (sChar <= 'Z'))
				|| ((sChar >= '0') && (sChar <= '9')) || (sChar == '_') || (sChar == '-');
		}

		// Copies a comment or a quoted string starting at sIndex. Returns the index after it.
		size_t CopyQuoted(const tString& sText, size_t sIndex, tString& sOut) {
			size_t wEnd;
			if ((sText[sIndex] == '/') && (sIndex + 1 < sText.size()) && (sText[sIndex + 1] == '*')) {
				wEnd = sText.find("*/", sIndex + 2);
				wEnd = (wEnd == tString::npos) ? sText.size() : wEnd + 2;
			} else {
				tChar wQuote = sText[sIndex];
				wEnd = sIndex + 1;
				while ((wEnd < sText.size()) && (sText[wEnd] != wQuote) && (sText[wEnd] != '\n')) {
					wEnd += (sText[wEnd] == '\\') ? 2 : 1;
				}
				wEnd = (wEnd < sText.size()) ? wEnd + 1 : sText.size();
			}
			sOut.append(sText, sIndex, wEnd - sIndex);
			return wEnd;
		}

	}

	tBool tWidgetFactory::ReadXml(tWidget* sParent, const tString& sPath) {
		RegisterWidgets();
		tXmlDocument wDocument;
		tXmlNode* wWindow = OpenWindow(wDocument, sPath);
		if (wWindow == nullptr) {
			return false;
		}
		AddWidgets(sParent, wWindow);
		return true;
	}

	tBool tWidgetFactory::ListScreens(const tString& sPath, std::vector<tString>& sIds, tString& sSharedStyle) {
		sIds.clear();
		sSharedStyle.clear();
		tXmlDocument wDocument;
		tXmlNode* wWindow = OpenWindow(wDocument, sPath);
		if (wWindow == nullptr) {
			return false;
		}
		for (tXmlNode* wChild = wWindow->FirstChild(); wChild != nullptr; wChild = wChild->Next()) {
			if (wChild->Name() == "style") {
				sSharedStyle += wChild->Text();
			} else if (wChild->Name() == "screen") {
				tString wId = wChild->AttributeString("id");
				if (wId.empty()) {
					std::cerr << "SkUI: <screen> without id in " << sPath << std::endl;
					continue;
				}
				if (std::find(sIds.begin(), sIds.end(), wId) != sIds.end()) {
					std::cerr << "SkUI: screen id " << wId << " is used twice in " << sPath << std::endl;
					continue;
				}
				sIds.push_back(wId);
			}
		}
		return true;
	}

	tBool tWidgetFactory::ReadScreen(tWidget* sParent, const tString& sPath, const tString& sScreenId, tString& sStyle) {
		RegisterWidgets();
		sStyle.clear();
		tXmlDocument wDocument;
		tXmlNode* wWindow = OpenWindow(wDocument, sPath);
		if (wWindow == nullptr) {
			return false;
		}
		for (tXmlNode* wChild = wWindow->FirstChild(); wChild != nullptr; wChild = wChild->Next()) {
			if ((wChild->Name() != "screen") || (wChild->AttributeString("id") != sScreenId)) {
				continue;
			}
			// The <style> of the screen is CSS text, everything else is a widget.
			for (tXmlNode* wItem = wChild->FirstChild(); wItem != nullptr; wItem = wItem->Next()) {
				if (wItem->Name() == "style") {
					sStyle += wItem->Text();
				}
			}
			AddWidgets(sParent, wChild);
			return true;
		}
		std::cerr << "SkUI: <screen id=\"" << sScreenId << "\"> is missing in " << sPath << std::endl;
		return false;
	}

	tString tWidgetFactory::ScopeStyle(const tString& sCss, const tString& sScope) {
		tString wOut;
		tInt wDepth = 0;
		tBool wAtRule = false;
		tBool wFirstClass = true;
		size_t wIndex = 0;
		while (wIndex < sCss.size()) {
			tChar wChar = sCss[wIndex];
			if ((wChar == '"') || (wChar == '\'') || ((wChar == '/') && (wIndex + 1 < sCss.size()) && (sCss[wIndex + 1] == '*'))) {
				wIndex = CopyQuoted(sCss, wIndex, wOut);
				continue;
			}
			if (wChar == '{') {
				wDepth++;
			} else if (wChar == '}') {
				wDepth = (wDepth > 0) ? wDepth - 1 : 0;
				if (wDepth == 0) {
					wAtRule = false;
					wFirstClass = true;
				}
			}
			if (wDepth > 0) {
				wOut += wChar;
				wIndex++;
				continue;
			}
			if (wChar == '@') {
				wAtRule = true;
			} else if ((wChar == ';') && wAtRule) {
				// An at-rule without a block ends here.
				wAtRule = false;
			}
			tBool wNextIdent = (wIndex + 1 < sCss.size()) && IsIdentChar(sCss[wIndex + 1]);
			if (!wAtRule && wNextIdent && ((wChar == '.') || (wChar == '#'))) {
				wOut += wChar;
				if ((wChar == '#') || wFirstClass) {
					wOut += sScope;
				}
				wFirstClass = false;
				wIndex++;
				continue;
			}
			if ((wChar == ',') || (wChar == ' ') || (wChar == '\t') || (wChar == '\n') || (wChar == '\r') || (wChar == '>')) {
				wFirstClass = true;
			}
			wOut += wChar;
			wIndex++;
		}
		return wOut;
	}

	tBool tWidgetFactory::LoadXml(tWidget* sRoot, const tString& sPath) {
		if (!ReadXml(sRoot, sPath)) {
			return false;
		}
		sRoot->AdoptWindowWidth();
		sRoot->ApplyFormat();
		return true;
	}

}
