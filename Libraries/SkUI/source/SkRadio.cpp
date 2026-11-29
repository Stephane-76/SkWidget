//=============================================================================
// SkRadio.cpp
// Circle mark and exclusive group. See SkRadio.hpp.
//=============================================================================
#include "../include/SkRadio.hpp"
#include "../include/SkWindow.hpp"

#include <vector>

namespace SkUI {

	tRadio::tRadio() : tLabel(),
		m_Name(),
		m_Check(false),
		m_Grouped(false) {}

	tRadio::tRadio(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable) :
		tLabel(sId, sDisplay, sUnitX, sUnitY, sUnitWidth, sUnitHeight, sFocusable),
		m_Name(),
		m_Check(false),
		m_Grouped(false) {}

	tRadio::~tRadio() {}

	tString tRadio::InternalClass() { return("radio"); }

	void tRadio::Name(tString sName) { m_Name = sName; }
	tString tRadio::Name() { return(m_Name); }

	tBool tRadio::Check() { return(m_Check); }

	void tRadio::ReadXML(tXmlNode* sNode) {
		tLabel::ReadXML(sNode);
		Name(sNode->AttributeString("name"));
		Check(sNode->AttributeBool("checked", false));
	}

	void tRadio::Properties(vector<tPropertyDesc>& sList) {
		tLabel::Properties(sList);
		AddProperty(sList, "name", "Content", tPropertyKind::Text);
		AddProperty(sList, "checked", "Content", tPropertyKind::Bool, "true|false");
	}

	tBool tRadio::PropertyText(const tChar* sName, tString& sValue) {
		if (tLabel::PropertyText(sName, sValue)) {
			return true;
		}
		tString wName = (sName != nullptr) ? tString(sName) : tString();
		if (wName == "name") { sValue = Name(); return true; }
		if (wName == "checked") { sValue = Check() ? "true" : "false"; return true; }
		return false;
	}

	tBool tRadio::SetPropertyText(const tChar* sName, const tString& sValue) {
		tString wName = (sName != nullptr) ? tString(sName) : tString();
		if (wName == "name") { Name(sValue); return true; }
		if (wName == "checked") { Check((sValue == "true") || (sValue == "1")); return true; }
		return tLabel::SetPropertyText(sName, sValue);
	}

	void tRadio::ClearOthers() {
		tWidget* wParent = Parent();
		if ((wParent == nullptr) || (m_Name == "")) {
			return;
		}
		tWidget::tVectorWidget wChildren;
		wParent->RenumOrder(wChildren);
		for (tWidget* wChild : wChildren) {
			tRadio* wRadio = dynamic_cast<tRadio*>(wChild);
			if ((wRadio == nullptr) || (wRadio == this) || (wRadio->m_Name != m_Name)) {
				continue;
			}
			wRadio->Check(false);
		}
	}

	tRadio* tRadio::Neighbor(tInt sDirection) {
		tWidget* wParent = Parent();
		if ((wParent == nullptr) || (m_Name == "") || (sDirection == 0)) {
			return(nullptr);
		}
		tWidget::tVectorWidget wChildren;
		wParent->RenumOrder(wChildren);
		std::vector<tRadio*> wGroup;
		for (tWidget* wChild : wChildren) {
			tRadio* wRadio = dynamic_cast<tRadio*>(wChild);
			if ((wRadio != nullptr) && (wRadio->m_Name == m_Name) && wRadio->IsEnabled()) {
				wGroup.push_back(wRadio);
			}
		}
		if (wGroup.size() < 2) {
			return(nullptr);
		}
		tSize wIndex = 0;
		for (tSize wInd = 0; wInd < wGroup.size(); wInd++) {
			if (wGroup[wInd] == this) {
				wIndex = wInd;
			}
		}
		tSize wCount = wGroup.size();
		tSize wNext = (sDirection > 0) ? ((wIndex + 1) % wCount) : ((wIndex + wCount - 1) % wCount);
		return(wGroup[wNext]);
	}

	void tRadio::Check(tBool sCheck) {
		if (m_Check == sCheck) {
			return;
		}
		m_Check = sCheck;
		if (sCheck) {
			ClearOthers();
		}
		InvalidateSelf();
		Changed.Emit(this, m_Check);
	}

	void tRadio::ApplyFormat() {
		tLabel::ApplyFormat();
		// Siblings exist once the parent lays the tree out. The first checked
		// radio in document order wins when several were marked in the XML.
		if (m_Grouped) {
			return;
		}
		m_Grouped = true;
		if (m_Check) {
			ClearOthers();
		}
	}

	// Circle inside the padding box, same slot as the check mark.
	SkRect RadioIconRect(const SkRect& sContent) {
		SkRect wContent = sContent;
		wContent.inset(1, 1);
		SkScalar wSide = wContent.height();
		if (wSide < 1) {
			wSide = 1;
		}
		SkScalar wTop = wContent.centerY() - wSide * 0.5f;
		return SkRect::MakeXYWH(wContent.fLeft, wTop, wSide, wSide);
	}

	// Checked fill is accent-color with a light dot. Unchecked fill is accent-off.
	void DrawRadioIcon(SkCanvas* sCanvas, const SkRect& sIcon, SkColor sFill, tBool sChecked) {
		SkPaint wPaint;
		wPaint.setAntiAlias(true);
		wPaint.setColor(sFill);
		sCanvas->drawOval(sIcon, wPaint);
		if (!sChecked) {
			return;
		}
		SkRect wDot = sIcon;
		wDot.inset(sIcon.width() * 0.30f, sIcon.height() * 0.30f);
		wPaint.setColor(SK_ColorWHITE);
		sCanvas->drawOval(wDot, wPaint);
	}

	SkRect tRadio::TextRect() {
		SkRect wRect = PaddingRect();
		wRect.fLeft = RadioIconRect(wRect).fRight + 12;
		return(wRect);
	}

	void tRadio::onPaint(SkCanvas* sCanvas) {
		tLabel::onPaint(sCanvas);
		SkRect wIcon = RadioIconRect(PaddingRect());
		const tFormatCss* wFormat = Format();
		const SkColor wOn = SkColorSetARGB(0xFF, 0x1A, 0x73, 0xE8);
		const SkColor wOff = SkColorSetARGB(0xFF, 0xD5, 0xDD, 0xE6);
		SkColor wFill = m_Check ? wOn : wOff;
		if (wFormat != nullptr) {
			if (m_Check && !wFormat->AccentColor().NotUse()) {
				wFill = wFormat->AccentColor().Color();
			} else if (!m_Check && !wFormat->AccentOff().NotUse()) {
				wFill = wFormat->AccentOff().Color();
			}
		}
		DrawRadioIcon(sCanvas, wIcon, wFill, m_Check);
	}

	tBool tRadio::onMouseDown(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) {
		tWidget::onMouseDown(sX, sY, sModifierKey);
		Check(true);
		return(true);
	}

	tBool tRadio::onMouseUp(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) {
		tWidget::onMouseUp(sX, sY, sModifierKey);
		return(true);
	}

	tBool tRadio::onChar(SkUnichar sChar, skui::ModifierKey sModifierKey) {
		// Space selects. It does not clear a radio that is already checked.
		if (sChar != ' ') {
			return(false);
		}
		Check(true);
		return(true);
	}

	tBool tRadio::onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) {
		if (sState != skui::InputState::kDown) {
			return(false);
		}
		tInt wDirection = 0;
		if ((sKey == skui::Key::kDown) || (sKey == skui::Key::kRight)) {
			wDirection = 1;
		} else if ((sKey == skui::Key::kUp) || (sKey == skui::Key::kLeft)) {
			wDirection = -1;
		} else {
			return(false);
		}
		tRadio* wNext = Neighbor(wDirection);
		if (wNext == nullptr) {
			return(false);
		}
		Window()->Focus(wNext);
		wNext->Check(true);
		return(true);
	}

}
