//=============================================================================
// SkTab.cpp
// Header buttons stay pressed on :active, like a toggle that does not release.
// Pages share the client area. Hidden pages stay in the tree.
//=============================================================================
#include "../include/SkTab.hpp"
#include "../include/SkLabel.hpp"
#include "../include/SkWindow.hpp"

#include <vector>

namespace SkUI {

	// Header of one page. A click selects. It does not toggle off.
	class tTabButton : public tLabel {
	private:
		tTabControl* m_Control;
		tInt         m_Index;
		tBool        m_Check;

		void SyncFormat();
	public:
		tTabButton(tTabControl* sControl, tInt sIndex);
		virtual ~tTabButton();

		tString InternalClass() override;

		void Check(tBool sCheck);

		tString RestingFormat() override;
		void DropHoverFormat() override;

		tBool onMouseDown(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) override;
		tBool onMouseUp(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) override;
		tBool onChar(SkUnichar sChar, skui::ModifierKey sModifierKey) override;
		tBool onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) override;
	};

	tTabButton::tTabButton(tTabControl* sControl, tInt sIndex) :
		tLabel("", tDisplay::Absolute, tUnitCss(), tUnitCss(), tUnitCss(), tUnitCss(), true),
		m_Control(sControl),
		m_Index(sIndex),
		m_Check(false) {}

	tTabButton::~tTabButton() {}

	tString tTabButton::InternalClass() { return("tab"); }

	void tTabButton::SyncFormat() {
		if ((Window() == nullptr) || (Window()->FormatRoot() == nullptr)) {
			return;
		}
		if (m_Check && HasSpeudoClass("active")) {
			ApplyFormat("active");
			return;
		}
		if ((Window()->Focus() == this) && HasSpeudoClass("focus")) {
			ApplyFormat("focus");
			return;
		}
		if ((Window()->Hover() == this) && HasSpeudoClass("hover")) {
			ApplyFormat("hover");
			return;
		}
		ApplyFormat(tWidget::RestingFormat());
	}

	void tTabButton::Check(tBool sCheck) {
		if (m_Check == sCheck) {
			return;
		}
		m_Check = sCheck;
		SyncFormat();
	}

	tString tTabButton::RestingFormat() {
		tString wBase = tWidget::RestingFormat();
		if (wBase == "disabled") {
			return(wBase);
		}
		if (m_Check && HasSpeudoClass("active")) {
			return("active");
		}
		return(wBase);
	}

	void tTabButton::DropHoverFormat() {
		if (m_Check && HasSpeudoClass("active")) {
			ApplyFormat("active");
			return;
		}
		tWidget::DropHoverFormat();
	}

	tBool tTabButton::onMouseDown(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) {
		tWidget::onMouseDown(sX, sY, sModifierKey);
		m_Control->Select(m_Index);
		return(true);
	}

	tBool tTabButton::onMouseUp(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) {
		tWidget::onMouseUp(sX, sY, sModifierKey);
		if (m_Check && HasSpeudoClass("active")) {
			ApplyFormat("active");
		}
		return(true);
	}

	tBool tTabButton::onChar(SkUnichar sChar, skui::ModifierKey sModifierKey) {
		if (sChar != ' ') {
			return(false);
		}
		m_Control->Select(m_Index);
		return(true);
	}

	tBool tTabButton::onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) {
		if (sState != skui::InputState::kDown) {
			return(false);
		}
		if (sKey == skui::Key::kOK) {
			m_Control->Select(m_Index);
			return(true);
		}
		tInt wDirection = 0;
		if (sKey == skui::Key::kLeft) {
			wDirection = -1;
		} else if (sKey == skui::Key::kRight) {
			wDirection = 1;
		} else {
			return(false);
		}
		tInt wNext = m_Index + wDirection;
		if ((wNext < 0) || (wNext >= m_Control->Count())) {
			return(true);
		}
		m_Control->Select(wNext);
		tTabButton* wButton = m_Control->Button(wNext);
		if ((wButton != nullptr) && (Window() != nullptr)) {
			Window()->Focus(wButton);
		}
		return(true);
	}

	tTab::tTab() : tWidget(),
		m_Text(),
		m_Selected(false) {}

	tTab::tTab(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable) :
		tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidth, sUnitHeight, sFocusable),
		m_Text(),
		m_Selected(false) {}

	tTab::~tTab() {}

	tString tTab::InternalClass() { return("tabpage"); }

	void tTab::Text(tString sText) { m_Text = sText; }
	tString tTab::Text() { return(m_Text); }

	void tTab::Selected(tBool sSelected) { m_Selected = sSelected; }
	tBool tTab::Selected() { return(m_Selected); }

	void tTab::ReadXML(tXmlNode* sNode) {
		tWidget::ReadXML(sNode);
		Text(sNode->AttributeString("text"));
		Selected(sNode->AttributeBool("selected", false));
		// A page always fills the area under the strip.
		Display(tDisplay::Client);
	}

	void tTab::Properties(vector<tPropertyDesc>& sList) {
		tWidget::Properties(sList);
		AddProperty(sList, "text", "Content", tPropertyKind::Text);
		AddProperty(sList, "selected", "Content", tPropertyKind::Bool, "true|false");
	}

	tBool tTab::PropertyText(const tChar* sName, tString& sValue) {
		if (tWidget::PropertyText(sName, sValue)) {
			return true;
		}
		tString wName = (sName != nullptr) ? tString(sName) : tString();
		if (wName == "text") { sValue = Text(); return true; }
		if (wName == "selected") { sValue = Selected() ? "true" : "false"; return true; }
		return false;
	}

	tBool tTab::SetPropertyText(const tChar* sName, const tString& sValue) {
		tString wName = (sName != nullptr) ? tString(sName) : tString();
		if (wName == "text") { Text(sValue); Invalidate(); return true; }
		if (wName == "selected") { Selected((sValue == "true") || (sValue == "1")); return true; }
		return tWidget::SetPropertyText(sName, sValue);
	}

	tTabControl::tTabControl() : tWidget(),
		m_Bar(nullptr),
		m_Index(-1) {
		MakeBar();
	}

	tTabControl::tTabControl(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable) :
		tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidth, sUnitHeight, sFocusable),
		m_Bar(nullptr),
		m_Index(-1) {
		MakeBar();
	}

	tTabControl::~tTabControl() {}

	tString tTabControl::InternalClass() { return("tabcontrol"); }

	void tTabControl::MakeBar() {
		tUnitCss wEmpty;
		tUnitCss wHeight(36, tUnitMetrics::pixels);
		m_Bar = new tWidget("tabbar", tDisplay::Top, wEmpty, wEmpty, wEmpty, wHeight, false);
		m_Bar->SubClass("tabbar");
		m_Bar->Layout(tLayout::InlineBlock);
		m_Bar->Gap(tUnitCss(4, tUnitMetrics::pixels));
		AddChildren(m_Bar);
	}

	void tTabControl::Collect(std::vector<tTab*>& sTabs) {
		sTabs.clear();
		tVectorWidget wChildren;
		RenumOrder(wChildren);
		for (tWidget* wChild : wChildren) {
			tTab* wTab = dynamic_cast<tTab*>(wChild);
			if (wTab != nullptr) {
				sTabs.push_back(wTab);
			}
		}
	}

	tTabButton* tTabControl::Button(tInt sIndex) {
		if ((sIndex < 0) || (sIndex >= tInt(m_Buttons.size()))) {
			return(nullptr);
		}
		return(m_Buttons[sIndex]);
	}

	tInt tTabControl::Count() {
		std::vector<tTab*> wTabs;
		Collect(wTabs);
		return(tInt(wTabs.size()));
	}

	tTab* tTabControl::Tab(tInt sIndex) {
		std::vector<tTab*> wTabs;
		Collect(wTabs);
		if ((sIndex < 0) || (sIndex >= tInt(wTabs.size()))) {
			return(nullptr);
		}
		return(wTabs[sIndex]);
	}

	tInt tTabControl::Index() { return(m_Index); }

	void tTabControl::Select(tInt sIndex) {
		std::vector<tTab*> wTabs;
		Collect(wTabs);
		if ((sIndex < 0) || (sIndex >= tInt(wTabs.size()))) {
			return;
		}
		if (m_Index == sIndex) {
			return;
		}
		m_Index = sIndex;
		for (tInt wInd = 0; wInd < tInt(wTabs.size()); wInd++) {
			tBool wOn = (wInd == sIndex);
			wTabs[wInd]->Visible(wOn);
			wTabs[wInd]->Selected(wOn);
			tTabButton* wButton = Button(wInd);
			if (wButton != nullptr) {
				wButton->Check(wOn);
			}
		}
		Changed.Emit(this, m_Index);
		if (Window() != nullptr) {
			// The layout skips a hidden page: the one that just appeared has no size yet.
			// While the control is being read it has no parent, and the caller lays it out.
			if (Parent() != nullptr) {
				ApplyFormat();
			}
			Invalidate();
		}
	}

	void tTabControl::BuildBar() {
		std::vector<tTab*> wTabs;
		Collect(wTabs);
		m_Buttons.clear();
		tInt wSelected = 0;
		tBool wFound = false;
		for (tInt wInd = 0; wInd < tInt(wTabs.size()); wInd++) {
			tTabButton* wButton = new tTabButton(this, wInd);
			tStringStream wId;
			wId << "tab" << wInd;
			wButton->Id(wId.str());
			wButton->Text(wTabs[wInd]->Text());
			m_Bar->AddChildren(wButton);
			m_Buttons.push_back(wButton);
			if (!wFound && wTabs[wInd]->Selected()) {
				wSelected = wInd;
				wFound = true;
			}
		}
		if (!wTabs.empty()) {
			Select(wSelected);
		}
	}

	void tTabControl::ReadXML(tXmlNode* sNode) {
		tWidget::ReadXML(sNode);
		BuildBar();
	}

}
