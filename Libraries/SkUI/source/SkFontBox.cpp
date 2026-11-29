//=============================================================================
// SkFontBox
/**
 * @page SkFontBox
 * @par
 * @par Family list taken from SkVisitorFont: one item per family, painted
 * with that face through tDelegateText.
 */
//=============================================================================
#include "../include/SkFontBox.hpp"
#include "../include/SkWindow.hpp"

#include <SkApplication.hpp>

#if defined(__APPLE__)
#include "include/ports/SkFontMgr_mac_ct.h"
#elif defined(_WIN32)
#ifndef SK_BUILD_FOR_WIN
#define SK_BUILD_FOR_WIN
#endif
#include "include/ports/SkTypeface_win.h"
#endif

namespace SkUI {

	namespace {

		// Row paint shared by the list and the combo popup.
		class tFontListVisitor : public tVisitorListBox {
		public:
			SkScalar onGetItemSize(tListBox* sSender, tListBoxItem* sListBoxItem, tTypeSelect sTypeSelect) override {
				if (sListBoxItem->Label() != "") {
					m_DelegateText.SetFont(sListBoxItem->Label());
				}
				return(tVisitorListBox::onGetItemSize(sSender, sListBoxItem, sTypeSelect));
			}

			void onPaint(tListBox* sSender, tListBoxItem* sListBoxItem, SkCanvas* sCanvas, SkRect sRect, tTypeSelect sTypeSelect) override {
				m_DelegateText.Rect(sRect);
				tFontControl::DrawFontName(m_DelegateText, sCanvas, sListBoxItem->Label());
			}
		};

		// One click on a row picks the family. The scrollbar is a child, so it
		// does not come through this handler.
		class tFontDropList : public tFontListBox {
			tFontComboBox* m_Owner;
		public:
			tFontDropList(tFontComboBox* sOwner, tString sId) :
				tFontListBox(sId, tDisplay::Client, tUnitCss(), tUnitCss(), tUnitCss(), tUnitCss(), true),
				m_Owner(sOwner) {}

			tBool onMouseDown(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) override {
				tBool wOk = tListBox::onMouseDown(sX, sY, sModifierKey);
				if (SelectIndex() >= 0) {
					m_Owner->ChooseFont(FontName());
				}
				return(wOk);
			}

			tBool onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) override {
				if ((sState == skui::InputState::kDown) && (sKey == skui::Key::kOK)) {
					if (SelectIndex() >= 0) {
						m_Owner->ChooseFont(FontName());
					}
					return(true);
				}
				return(tListBox::onKey(sKey, sState, sModifierKey));
			}
		};

	}

	// tFontControl ===========================================================
	tFontControl::tFontControl() : tClass() {
#if defined(__APPLE__)
		m_FontMgr = SkFontMgr_New_CoreText(nullptr);
#elif defined(_WIN32)
		m_FontMgr = SkFontMgr_New_DirectWrite();
#elif defined(__EMSCRIPTEN__)
		// No system fonts in the browser: the families are the files the page
		// put in the memory file system, read by the window (SkWindowWasm.cpp).
		m_FontMgr = tWindow::Instance()->FontMgr();
#else
		m_FontMgr = SkFontMgr::RefEmpty();
#endif
	}

	tFontControl::~tFontControl() {}

	tVectorString tFontControl::Families() {
		tVectorString wNames;
		if (m_FontMgr == nullptr) {
			return(wNames);
		}
		for (tInt wIndex = 0; wIndex < m_FontMgr->countFamilies(); wIndex++) {
			SkString wFamilyName;
			m_FontMgr->getFamilyName(wIndex, &wFamilyName);
			sk_sp<SkFontStyleSet> wStyleSet(m_FontMgr->createStyleSet(wIndex));
			if ((wStyleSet == nullptr) || (wStyleSet->count() == 0)) {
				continue;
			}
			// First style only. The family name is the item label.
			wNames.push_back(tString(wFamilyName.c_str()));
		}
		return(wNames);
	}

	void tFontControl::DrawFontName(tDelegateText& sText, SkCanvas* sCanvas, tString sName) {
		if (sName != "") {
			sText.SetFont(sName);
		}
		SkScalar* wCharSize = (SkScalar*)tApplication::Instance()->AllocTemporary(sizeof(SkScalar) * sName.length());
		SkScalar wTotalSize;
		sText.GetTextRunAdvances(sName, wCharSize, wTotalSize);
		sText.DrawText(sCanvas, sName);
	}

	// tFontListBox ===========================================================
	tFontListBox::tFontListBox() : tListBox(), tFontControl() {
		Fill();
	}

	tFontListBox::tFontListBox(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) :
		tListBox(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable),
		tFontControl() {
		Fill();
	}

	tFontListBox::~tFontListBox() {}

	tString tFontListBox::InternalClass() { return("fontlistbox"); }

	void tFontListBox::Fill() {
		Visitor(new tFontListVisitor());
		tVectorString wNames = Families();
		for (tSize wIndex = 0; wIndex < wNames.size(); wIndex++) {
			AddItem(wNames[wIndex], nullptr);
		}
		AddVertScrollBar();
	}

	void tFontListBox::FontName(tString sName) {
		for (tInt wIndex = 0; ListBoxItem(wIndex) != nullptr; wIndex++) {
			if (ListBoxItem(wIndex)->Label() == sName) {
				SelectIndex(wIndex);
				return;
			}
		}
	}

	tString tFontListBox::FontName() {
		tListBoxItem* wItem = ListBoxItem(SelectIndex());
		if (wItem == nullptr) {
			return("");
		}
		return(wItem->Label());
	}

	void tFontListBox::ReadXML(tXmlNode* sNode) {
		tWidget::ReadXML(sNode);
		const tChar* wFont = sNode->Attribute("font");
		if (wFont != nullptr) {
			FontName(tString(wFont));
		}
	}

	// tFontComboBox ==========================================================
	tFontComboBox::tFontComboBox() : tComboBox(), tFontControl(), m_Drop(nullptr), m_Name("") {
		Fill();
	}

	tFontComboBox::tFontComboBox(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) :
		tComboBox(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable),
		tFontControl(), m_Drop(nullptr), m_Name("") {
		Fill();
	}

	tFontComboBox::~tFontComboBox() {}

	tString tFontComboBox::InternalClass() { return("fontcombobox"); }

	void tFontComboBox::Fill() {
		SvgDropDown("chevron_down");
	}

	void tFontComboBox::EnsureDrop() {
		if (m_Drop != nullptr) {
			return;
		}
		tString wId = Id();
		if (wId == "") {
			wId = "FontCombo";
		}
		if (tUnitCss(m_ListHeight).Empty()) {
			m_ListHeight = tUnitCss(280, tUnitMetrics::pixels);
		}
		tUnitCss wWidth = m_ListWidth;
		if (tUnitCss(wWidth).Empty()) {
			wWidth = tUnitCss(180, tUnitMetrics::pixels);
		}
		tPopup* wPopup = new tPopup(wId + ".Drop", tDisplay::Absolute,
			tUnitCss(), tUnitCss(), wWidth, m_ListHeight, false);
		tFontDropList* wList = new tFontDropList(this, wId + ".List");
		// Item rows use .fontlist.item. The popup frame supplies the box.
		wList->SubClass("fontlist");
		wPopup->AddChildren(wList);
		wPopup->Opened.Connect([wList](tModal*) { wList->RevealSelect(); });
		Popup(wPopup);
		m_Drop = wList;
	}

	void tFontComboBox::onPopupOpen(tPopup* sPopup) {
		EnsureDrop();
		// list-w wins. Otherwise the list is as wide as the field.
		if (tUnitCss(m_ListWidth).Empty()) {
			SkScalar wWidth = Width() / Zoom();
			if (wWidth < 1) {
				wWidth = 180;
			}
			sPopup->UnitWidth(tUnitCss(wWidth, tUnitMetrics::pixels));
		}
		if (m_Drop != nullptr) {
			m_Drop->FontName(m_Name);
		}
	}

	void tFontComboBox::FontName(tString sName) {
		if (sName == m_Name) {
			return;
		}
		m_Name = sName;
		Text(sName);
		InvalidateSelf();
		FontChanged.Emit(this, sName);
	}

	tString tFontComboBox::FontName() { return(m_Name); }

	void tFontComboBox::ChooseFont(tString sName) {
		FontName(sName);
		tPopup* wPopup = Popup();
		if ((wPopup != nullptr) && wPopup->IsOpen()) {
			wPopup->Close("ok");
		}
	}

	void tFontComboBox::ReadXML(tXmlNode* sNode) {
		// tButton reads geometry. The drop-down is a listbox, not a menu.
		tButton::ReadXML(sNode);
		Placeholder(sNode->AttributeString("text"));
		if (sNode->Attribute("list-w") != nullptr) {
			m_ListWidth = tWidget::UnitFromText(sNode->Attribute("list-w"));
		}
		if (sNode->Attribute("list-h") != nullptr) {
			m_ListHeight = tWidget::UnitFromText(sNode->Attribute("list-h"));
		}
		tString wDrop = sNode->AttributeString("svg-dropdown");
		if (wDrop != "") {
			SvgDropDown(wDrop);
		}
		EnsureDrop();
		// A combo declared in XML starts on the first family. One made from code starts empty:
		// opening it must not choose a font.
		if ((m_Name == "") && (m_Drop != nullptr) && (m_Drop->ListBoxItem(0) != nullptr)) {
			FontName(m_Drop->ListBoxItem(0)->Label());
		}
		const tChar* wFont = sNode->Attribute("font");
		if (wFont != nullptr) {
			FontName(tString(wFont));
		}
	}

	void tFontComboBox::onPaint(SkCanvas* sCanvas) {
		if (m_Name != "") {
			m_DelegateText.SetFont(m_Name);
		}
		tComboBox::onPaint(sCanvas);
	}

	tBool tFontComboBox::onMouseDown(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) {
		// From XML the drop-down exists since ReadXML. From code it is built here, before the
		// button asks whether it has a popup to open on the press.
		EnsureDrop();
		return(tComboBox::onMouseDown(sX, sY, sModifierKey));
	}

	tBool tFontComboBox::onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) {
		EnsureDrop();
		return(tComboBox::onKey(sKey, sState, sModifierKey));
	}

} // end of namespace SkUI
