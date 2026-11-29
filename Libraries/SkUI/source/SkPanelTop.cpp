//=============================================================================
// SKPanelTop Control element at the bottom of the window (change size).
/**
 * @page SkSVG
 * @par
 * @par SkWidget defines Control element at the top of the window (change size).
 */
//=============================================================================
#include "../include/SkPanelTop.hpp"

namespace SkUI {

	class SkTopButtonEvent : public tVisitorButton {


		void onClick(tWidget* sSender) override {
			if (sSender->Id() == "PanelTopClose") {
				sSender->Parent()->Parent()->Hide();
			}
			if (sSender->Id() == "PanelTopClient") {
				tWidget* wContainer = sSender->Parent(1);
				if (wContainer != nullptr) {
					wContainer->Display(tDisplay::Client);
					tWidget* wParent = wContainer->Parent();
					if (wParent != nullptr) {
						//wParent->SetChildrenPos();

						wParent->ApplyFormat();
						wContainer->InvalidateWidthChildren();
					}
				}
			}
			if (sSender->Id() == "PanelTopIcon") {
				tWidget* wContainer = sSender->Parent(1);
				if (wContainer != nullptr) {
					wContainer->Display(tDisplay::Absolute);
					wContainer->SetPositionAndSize();
					tWidget* wParent = wContainer->Parent();
					if (wParent != nullptr) wParent->ApplyFormat();
					wContainer->InvalidateWidthChildren();
				}
			}
		}
	};


	tPanelTop::tPanelTop() : tWidget() {}

	tPanelTop::tPanelTop(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable) :
		tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidth, sUnitHeight, sFocusable) {

		tFormatRoot* wFormatRoot = tWindow::Instance()->FormatRoot();

        tFormatCss* wFormatCss = wFormatRoot->Format("#PanelTopClose");
            if (wFormatCss==nullptr) {
                // Make Format for button
                /* Emscripten Warning Unused Variable */
                /* SkFormatCss* wFormatCss =*/ wFormatRoot->AllocFormat("#PanelTopClose");
                
                tUnitRectCss wMargin;
                wMargin.All().Unit(tUnitCss(5, tUnitMetrics::pixels));
                wFormatRoot->Margin(wMargin);
                
                tBorderRectCss wBorderRect;
                wBorderRect.Radius().Unit(tUnitCss(50, tUnitMetrics::percent));
                wBorderRect.All().Width(tUnitCss(0, tUnitMetrics::pixels));
                wBorderRect.All().Color().Color(t_Color::Black);
                wFormatRoot->BorderRect(wBorderRect);
                wFormatRoot->BackgroundColor().Color(t_Color::Black);
                wFormatRoot->Validate();
                
                /* wFormatCss = */ wFormatRoot->AllocFormat("#PanelTopIcon");
                wFormatRoot->Margin(wMargin);
                wFormatRoot->BorderRect(wBorderRect);
                wFormatRoot->BackgroundColor().Color(t_Color::Red);
                wFormatRoot->Validate();
                
                /* wFormatCss = */ wFormatRoot->AllocFormat("#PanelTopClient");
                wFormatRoot->Margin(wMargin);
                wFormatRoot->BorderRect(wBorderRect);
                wFormatRoot->BackgroundColor().Color(t_Color::Blue);
                wFormatRoot->Validate();
                
                /* wFormatCss = */ wFormatRoot->AllocFormat("#PanelTopClose:active");
                wFormatRoot->BackgroundColor().Color(t_Color::White);
                wFormatRoot->Validate();
                
                /* wFormatCss = */ wFormatRoot->AllocFormat("#PanelTopIcon:active");
                wFormatRoot->BackgroundColor().Color(t_Color::White);
                wFormatRoot->Validate();
                
                /* wFormatCss = */ wFormatRoot->AllocFormat("#PanelTopClient:active");
                wFormatRoot->BackgroundColor().Color(t_Color::White);
                wFormatRoot->Validate();
                
                tButton* wButtonClose = new tButton("PanelTopClose",
                                                    tDisplay::Right,
                                                    tUnitCss(0, tUnitMetrics::pixels),
                                                    tUnitCss(0, tUnitMetrics::pixels),
                                                    sUnitHeight,
                                                    tUnitCss(10, tUnitMetrics::pixels), false);
                this->AddChildren(wButtonClose);
                wButtonClose->Visitor(new SkTopButtonEvent());
                
                tButton* wButtonIcon = new tButton("PanelTopIcon",
                                                   tDisplay::Right,
                                                   tUnitCss(0, tUnitMetrics::pixels),
                                                   tUnitCss(0, tUnitMetrics::pixels),
                                                   sUnitHeight,
                                                   tUnitCss(10, tUnitMetrics::pixels), false);
                this->AddChildren(wButtonIcon);
                wButtonIcon->Visitor(new SkTopButtonEvent());
                
                tButton* wButtonClient = new tButton("PanelTopClient",
                                                     tDisplay::Right,
                                                     tUnitCss(0, tUnitMetrics::pixels),
                                                     tUnitCss(1, tUnitMetrics::pixels),
                                                     sUnitHeight,
                                                     tUnitCss(10, tUnitMetrics::pixels), false);
                this->AddChildren(wButtonClient);
                wButtonClient->Visitor(new SkTopButtonEvent());
            }
	}

	tPanelTop::~tPanelTop() {};

	tString tPanelTop::InternalClass() { return("panel_top"); };

	void tPanelTop::ApplyFormat() {

		tWidget::ApplyFormat();
		/*
		for (auto wWidget : m_Children) {
			wWidget->ApplyFormat();
		}
		*/
	};

	tBool tPanelTop::onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey) {
		SkPoint wGlobal;
		PointChildToGlobal(sX, sY, wGlobal);

		if (m_Parent != nullptr) {
			m_Parent->PointGlobalToChild(wGlobal.fX, wGlobal.fY, m_Click);
			m_Parent->TopChildren(this);
			Window()->Capture(this);
			m_LastPos.fX = m_Click.fX;
			m_LastPos.fY = m_Click.fY;
			m_Moved = true;
		}
		return(true);
	}

	tBool tPanelTop::onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey) {
		// Release Capture
		Window()->Capture(nullptr);

		m_Moved = false;
		InvalidateSelf();
		return(true);
	}

	tBool tPanelTop::onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey) {
		if (Window()->Capture() == this) {
			SkPoint wGlobal;
			PointChildToGlobal(sX, sY, wGlobal);
			if (m_Parent != nullptr) {
				if (m_Moved) {
					m_Parent->PointGlobalToChild(wGlobal.fX, wGlobal.fY, m_Click);
					SkPoint wDiff{ m_Click.fX - m_LastPos.fX, m_Click.fY - m_LastPos.fY };
					SkPoint wPosition = m_Parent->Position();
					wPosition.fX += wDiff.fX;
					wPosition.fY += wDiff.fY;

					m_Parent->Position(wPosition);
					if (Window()->Capture() != nullptr)   Window()->Invalidate();
				}
			}
		}
		return(true);
	}

};
