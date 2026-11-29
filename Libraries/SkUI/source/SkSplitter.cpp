//=============================================================================
// SkSplitter.cpp
/**
 * @page SkSplitter
 * @par
 * @par Draggable bar between two docked panes. See SkSplitter.hpp.
 */
//=============================================================================

#include "../include/SkSplitter.hpp"
#include "../include/SkWindow.hpp"

namespace SkUI {

	tSplitter::tSplitter() : tWidget(), m_TargetId(), m_Target(nullptr), m_PressGlobal{ 0, 0 }, m_PressSize(0) {}

	tSplitter::tSplitter(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable) :
		tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidth, sUnitHeight, sFocusable), m_TargetId(), m_Target(nullptr), m_PressGlobal{ 0, 0 }, m_PressSize(0) {}

	tSplitter::~tSplitter() {}

	tString tSplitter::InternalClass() { return("splitter"); }

	void tSplitter::ReadXML(tXmlNode* sNode) {
		tWidget::ReadXML(sNode);
		TargetId(sNode->AttributeString("target"));
	}

	void tSplitter::Properties(vector<tPropertyDesc>& sList) {
		tWidget::Properties(sList);
		AddProperty(sList, "target", "Content", tPropertyKind::Text);
	}

	tBool tSplitter::PropertyText(const tChar* sName, tString& sValue) {
		if (tWidget::PropertyText(sName, sValue)) {
			return true;
		}
		if (tString(sName != nullptr ? sName : "") == "target") {
			sValue = TargetId();
			return true;
		}
		return false;
	}

	tBool tSplitter::SetPropertyText(const tChar* sName, const tString& sValue) {
		if (tString(sName != nullptr ? sName : "") == "target") {
			TargetId(sValue);
			return true;
		}
		return tWidget::SetPropertyText(sName, sValue);
	}

	void    tSplitter::TargetId(tString sId) { m_TargetId = sId; }
	tString tSplitter::TargetId() { return(m_TargetId); }

	tWidget* tSplitter::Target() { return(FindTarget()); }

	tWidget* tSplitter::FindTarget() {
		tWidget* wParent = Parent();
		if (wParent == nullptr) {
			return(nullptr);
		}
		if (m_TargetId != "") {
			return(wParent->Find(m_TargetId));
		}
		// TopChildren reorders the paint list; RenumOrder gives the document order back.
		tVectorWidget wChildren;
		wParent->RenumOrder(wChildren);
		tWidget* wPrevious = nullptr;
		for (tWidget* wChild : wChildren) {
			if (wChild == this) {
				return(wPrevious);
			}
			if (wChild->InFlow()) {
				wPrevious = wChild;
			}
		}
		return(nullptr);
	}

	tBool tSplitter::IsHorizontalDrag(tWidget* sTarget) {
		tDisplay wDisplay = sTarget->Display();
		return((wDisplay == tDisplay::Left) || (wDisplay == tDisplay::Right));
	}

	SkScalar tSplitter::SizeFor(SkPoint sGlobal) {
		tWidget* wParent = Parent();
		tBool wHorizontal = IsHorizontalDrag(m_Target);
		tDisplay wDisplay = m_Target->Display();
		// Moving away from the target's edge grows it: right / bottom panes grow leftward / upward.
		tBool wReversed = (wDisplay == tDisplay::Right) || (wDisplay == tDisplay::Bottom);
		SkScalar wDelta = wHorizontal ? (sGlobal.fX - m_PressGlobal.fX) : (sGlobal.fY - m_PressGlobal.fY);
		SkScalar wSize = m_PressSize + (wReversed ? -wDelta : wDelta);
		// Keep the bar itself inside the parent.
		SkRect wField = wParent->PaddingRect();
		SkScalar wRoom = (wHorizontal ? wField.width() - Width() : wField.height() - Height());
		if (wSize > wRoom) {
			wSize = wRoom;
		}
		if (wSize < 0) {
			wSize = 0;
		}
		// Target min / max from attributes and CSS, zoomed like wSize.
		return(m_Target->ClampAxis(wSize, wHorizontal ? wField.width() : wField.height(), wHorizontal));
	}

	tMouseCursor tSplitter::CursorAt(SkScalar sX, SkScalar sY) {
		if (MouseCursor() != tMouseCursor::Default) {
			return(MouseCursor());
		}
		tWidget* wTarget = (m_Target != nullptr) ? m_Target : FindTarget();
		if (wTarget == nullptr) {
			return(tMouseCursor::Default);
		}
		return(IsHorizontalDrag(wTarget) ? tMouseCursor::ResizeEW : tMouseCursor::ResizeNS);
	}

	tBool tSplitter::onMouseDown(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) {
		tWidget::onMouseDown(sX, sY, sModifierKey);
		m_Target = FindTarget();
		if (m_Target == nullptr) {
			return(true);
		}
		// Root coordinates: the bar moves under the mouse during the drag, its own do not hold.
		PointChildToGlobal(sX, sY, m_PressGlobal);
		m_PressSize = IsHorizontalDrag(m_Target) ? m_Target->Width() : m_Target->Height();
		Window()->Capture(this);
		return(true);
	}

	tBool tSplitter::onMouseMove(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) {
		if ((Window()->Capture() != this) || (m_Target == nullptr)) {
			return(tWidget::onMouseMove(sX, sY, sModifierKey));
		}
		SkPoint wGlobal;
		PointChildToGlobal(sX, sY, wGlobal);
		SkScalar wSize = SizeFor(wGlobal);
		tBool wHorizontal = IsHorizontalDrag(m_Target);
		SkScalar wCurrent = wHorizontal ? m_Target->Width() : m_Target->Height();
		if (wSize == wCurrent) {
			return(true);
		}
		// Units are unzoomed: the dock layout multiplies them back.
		tUnitCss wUnit(wSize / m_Target->Zoom(), tUnitMetrics::pixels);
		if (wHorizontal) {
			m_Target->UnitWidth(wUnit);
		} else {
			m_Target->UnitHeight(wUnit);
		}
		// The parent lays out the target, this bar and the client again.
		tWidget* wParent = Parent();
		wParent->ApplyFormat();
		// The parent reset every child to its resting style; the bar stays pressed.
		ApplyFormat("active");
		wParent->Invalidate();
		Moved.Emit(this, wSize / m_Target->Zoom());
		return(true);
	}

	tBool tSplitter::onMouseUp(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) {
		m_Target = nullptr;
		return(tWidget::onMouseUp(sX, sY, sModifierKey));
	}

} // end of namespace SkUI
