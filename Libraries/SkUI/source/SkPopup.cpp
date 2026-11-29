//=============================================================================
// SkPopup.cpp
/**
 * @page SkPopup
 * @par
 * @par Anchored modal declared in XML. See SkPopup.hpp.
 */
//=============================================================================

#include "../include/SkPopup.hpp"
#include "../include/SkWindow.hpp"

namespace SkUI {

	namespace {
		// Space between the anchor and the popup, in zoomed pixels.
		const SkScalar k_AnchorGap = 2;
	}

	tPopup::tPopup() : tModal(), m_Anchor(nullptr), m_OutsideAction("cancel") {
		ForgetAnchorOnClose();
	}

	tPopup::tPopup(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable) :
		tModal(sId, sDisplay, sUnitX, sUnitY, sUnitWidth, sUnitHeight, sFocusable), m_Anchor(nullptr), m_OutsideAction("cancel") {
		ForgetAnchorOnClose();
	}

	void tPopup::ForgetAnchorOnClose() {
		// The anchor may be deleted while the popup is closed: do not keep it.
		Closed.Connect([this](tModal*, tString) { m_Anchor = nullptr; });
	}

	tPopup::~tPopup() {}

	tString tPopup::InternalClass() { return("popup"); }

	void tPopup::ReadXML(tXmlNode* sNode) {
		tModal::ReadXML(sNode);
		if (sNode->Attribute("outside") != nullptr) {
			OutsideAction(sNode->AttributeString("outside"));
		}
	}

	void    tPopup::OutsideAction(tString sAction) { m_OutsideAction = sAction; }
	tString tPopup::OutsideAction() { return(m_OutsideAction); }
	tWidget* tPopup::Anchor() { return(m_Anchor); }

	tBool tPopup::Open(tWidget* sAnchor) {
		m_Anchor = sAnchor;
		if (!tModal::Open()) {
			m_Anchor = nullptr;
			return(false);
		}
		return(true);
	}

	void tPopup::Place() {
		tWidget* wRoot = Window()->Root();
		if ((wRoot == nullptr) || (m_Anchor == nullptr)) {
			return;
		}
		// Anchor box in root coordinates, scroll offsets included. Zoomed pixels, like m_Size.
		SkPoint wGlobal;
		m_Anchor->PointChildToGlobal(0, 0, wGlobal);
		SkPoint wTopLeft;
		wRoot->PointGlobalToChild(wGlobal.fX, wGlobal.fY, wTopLeft);
		SkRect wAnchor = SkRect::MakeXYWH(wTopLeft.fX, wTopLeft.fY, m_Anchor->Width(), m_Anchor->Height());
		SkRect wBounds = wRoot->PaddingRect();
		SkPoint wSize = Size();

		SkScalar wX = wAnchor.fLeft;
		if (wX + wSize.fX > wBounds.fRight) {
			wX = wBounds.fRight - wSize.fX;
		}
		if (wX < wBounds.fLeft) {
			wX = wBounds.fLeft;
		}
		SkScalar wY = wAnchor.fBottom + k_AnchorGap;
		if ((wY + wSize.fY > wBounds.fBottom) && (wAnchor.fTop - k_AnchorGap - wSize.fY >= wBounds.fTop)) {
			// No room below: open above the anchor.
			wY = wAnchor.fTop - k_AnchorGap - wSize.fY;
		}
		if (wY + wSize.fY > wBounds.fBottom) {
			wY = wBounds.fBottom - wSize.fY;
		}
		if (wY < wBounds.fTop) {
			wY = wBounds.fTop;
		}
		Position(SkPoint{ wX, wY });
	}

	void tPopup::ApplyFormat() {
		if (IsOpen() && (m_Anchor != nullptr)) {
			Place();
			tWidget::ApplyFormat();
			return;
		}
		// No anchor: centered, like a modal.
		tModal::ApplyFormat();
	}

	tBool tPopup::onMouseDown(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) {
		// The window sends every press to the modal first, in its coordinates.
		if (IsOpen() && !m_DelegateCss.PointInMargin(SkPoint{ sX, sY })) {
			if (m_OutsideAction != "") {
				Close(m_OutsideAction);
			}
			// Swallowed either way: the page behind must not get the press.
			return(false);
		}
		return(tModal::onMouseDown(sX, sY, sModifierKey));
	}

} // end of namespace SkUI
