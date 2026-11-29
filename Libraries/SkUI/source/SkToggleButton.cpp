//=============================================================================
// SkToggleButton.cpp
// Looks like a button. Checked holds the :active rule until the next click.
//=============================================================================
#include "../include/SkToggleButton.hpp"
#include "../include/SkWindow.hpp"

namespace SkUI {

	tToggleButton::tToggleButton() : tLabel(),
		m_Check(false), m_SvgKey("") {}

	tToggleButton::tToggleButton(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable) :
		tLabel(sId, sDisplay, sUnitX, sUnitY, sUnitWidth, sUnitHeight, sFocusable),
		m_Check(false), m_SvgKey("") {}

	tToggleButton::~tToggleButton() {}

	tString tToggleButton::InternalClass() { return("togglebutton"); }

	void tToggleButton::ReadSvg(tXmlNode* sNode) {
		tString wKey = sNode->AttributeString("svg-icon");
		if (wKey != "") {
			SvgKey(wKey);
		}
	}

	void tToggleButton::SvgKey(tString sSvgKey) { m_SvgKey = sSvgKey; }
	tString tToggleButton::SvgKey() { return(m_SvgKey); }

	SkRect tToggleButton::IconRect() {
		if (m_SvgKey == "") {
			return SkRect::MakeEmpty();
		}
		SkRect wContent = PaddingRect();
		SkScalar wSide = wContent.height();
		if (wSide > wContent.width()) {
			wSide = wContent.width();
		}
		if (wSide < 1) {
			wSide = 1;
		}
		// A hair of air keeps a full-bleed glyph off the border.
		wSide *= 0.84f;
		return SkRect::MakeXYWH(wContent.centerX() - wSide * 0.5f, wContent.centerY() - wSide * 0.5f, wSide, wSide);
	}

	void tToggleButton::onPaint(SkCanvas* sCanvas) {
		tLabel::onPaint(sCanvas);
		SkRect wIcon = IconRect();
		if (!wIcon.isEmpty()) {
			Window()->ResourceRoot()->PaintSvg(m_SvgKey, sCanvas, wIcon);
		}
	}

	void tToggleButton::Toggle() {
		Check(!m_Check);
	}

	tBool tToggleButton::Check() { return(m_Check); }

	void tToggleButton::ReadXML(tXmlNode* sNode) {
		tLabel::ReadXML(sNode);
		Check(sNode->AttributeBool("checked", false));
	}

	void tToggleButton::Properties(vector<tPropertyDesc>& sList) {
		tLabel::Properties(sList);
		AddProperty(sList, "svg-icon", "Content", tPropertyKind::Text);
		AddProperty(sList, "checked", "Content", tPropertyKind::Bool, "true|false");
	}

	tBool tToggleButton::PropertyText(const tChar* sName, tString& sValue) {
		if (tLabel::PropertyText(sName, sValue)) {
			return true;
		}
		tString wName = (sName != nullptr) ? tString(sName) : tString();
		if (wName == "svg-icon") { sValue = m_SvgKey; return true; }
		if (wName == "checked") { sValue = m_Check ? "true" : "false"; return true; }
		return false;
	}

	tBool tToggleButton::SetPropertyText(const tChar* sName, const tString& sValue) {
		tString wName = (sName != nullptr) ? tString(sName) : tString();
		if (wName == "svg-icon") { SvgKey(sValue); Invalidate(); return true; }
		if (wName == "checked") { Check((sValue == "true") || (sValue == "1")); return true; }
		return tLabel::SetPropertyText(sName, sValue);
	}

	void tToggleButton::SyncFormat() {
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

	void tToggleButton::Check(tBool sCheck) {
		if (m_Check == sCheck) {
			return;
		}
		m_Check = sCheck;
		Changed.Emit(this, m_Check);
		SyncFormat();
	}

	tString tToggleButton::RestingFormat() {
		tString wBase = tWidget::RestingFormat();
		if (wBase == "disabled") {
			return(wBase);
		}
		if (m_Check && HasSpeudoClass("active")) {
			return("active");
		}
		return(wBase);
	}

	void tToggleButton::DropHoverFormat() {
		if (m_Check && HasSpeudoClass("active")) {
			ApplyFormat("active");
			return;
		}
		tWidget::DropHoverFormat();
	}

	tBool tToggleButton::onMouseDown(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) {
		tWidget::onMouseDown(sX, sY, sModifierKey);
		Toggle();
		return(true);
	}

	tBool tToggleButton::onMouseUp(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) {
		tWidget::onMouseUp(sX, sY, sModifierKey);
		// Mouse-up restores :hover or :focus. A checked button stays pressed.
		if (m_Check && HasSpeudoClass("active")) {
			ApplyFormat("active");
		}
		return(true);
	}

	tBool tToggleButton::onChar(SkUnichar sChar, skui::ModifierKey sModifierKey) {
		if (sChar != ' ') {
			return(false);
		}
		Toggle();
		return(true);
	}

	tBool tToggleButton::onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) {
		if ((sState != skui::InputState::kDown) || (sKey != skui::Key::kOK)) {
			return(false);
		}
		Toggle();
		return(true);
	}

} // end of namespace SkUI
