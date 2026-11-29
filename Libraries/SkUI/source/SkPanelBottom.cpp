//=============================================================================
// SkPanelBottom Control element at the bottom of the window (change size).
/**
 * @page SkSVG
 * @par
 * @par SkWidget defines Control element at the top of the window (change size).
 */
 //=============================================================================
#include "../include/SkPanelBottom.hpp"


namespace SkUI {


	tPanelBottom::tPanelBottom() : tWidget() {}

	tPanelBottom::tPanelBottom(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable) :
		tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidth, sUnitHeight, sFocusable) {}

	tPanelBottom::~tPanelBottom() {};

	tString tPanelBottom::InternalClass() { return("panel_bottom"); };


	tBool tPanelBottom::onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
		tWidget::onMouseDown(sX, sY, sModifierKey);
		SkPoint wGlobal;
		PointChildToGlobal(sX, sY, wGlobal);

		if (m_Parent != nullptr) {
			m_Parent->PointGlobalToChild(wGlobal.fX, wGlobal.fY, m_Parent->Click());
			m_Parent->TopChildren(this);
			Window()->Capture(this);
			m_LastPos.fX = m_Parent->Click().fX;
			m_LastPos.fY = m_Parent->Click().fY;
			m_Sized = true;
		}
		return(true);
	}

	tBool tPanelBottom::onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
		tWidget::onMouseUp(sX, sY, sModifierKey);
		m_Sized = false;
		Invalidate();
		return(true);
	}

	tBool tPanelBottom::onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
		tWidget::onMouseMove(sX, sY, sModifierKey);
		if (Window()->Capture() == this) {
			if (m_Parent != nullptr) {
				if (m_Sized) {
					SkPoint wGlobal;
					PointChildToGlobal(sX, sY, wGlobal);
					m_Parent->PointGlobalToChild(wGlobal.fX, wGlobal.fY, m_Parent->Click());
					SkPoint wDiff{ m_Parent->Click().fX - m_LastPos.fX, m_Parent->Click().fY - m_LastPos.fY};
					SkPoint wSize= m_Parent->Size();
					wSize.fX += wDiff.fX;
					wSize.fY += wDiff.fY;
					m_Parent->Size(wSize);
					
					m_LastPos.fX = m_Parent->Click().fX;
					m_LastPos.fY = m_Parent->Click().fY;

					//m_Parent->ApplyFormat();
					m_Parent->InvalidateWidthChildren();
					m_Parent->ApplyFormat();
					
					//m_Parent->onResize(wSize.fX, wSize.fY);

					tWidget* wParent = Parent(1);
					if (wParent != nullptr) {
						//wParent->ApplyFormat();
						
						wParent->InvalidateSelf();
					}
				}
			}
		}
		return(true);
	}

};


