//=============================================================================
// SkScroll Element Scroll
/**
 * @page SkScroll
 * @par
 * @par SkScroll defines the Scroll
 */
 //! Class ancestor of all classes
//=============================================================================
#include "../include/SkScroll.hpp"
#include "../include/SkWindow.hpp"

namespace SkUI {

    tScroll::tScroll() : tWidget(),m_ScrollView(nullptr),m_VertScrollBar(nullptr),m_HorzScrollBar(nullptr) {}

    tScroll::tScroll(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable) :
        SkUI::tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidth, sUnitHeight, sFocusable) {

        m_ScrollView = new tScrollView(sId + "_C",
            tDisplay::Client,
            tUnitCss(0, tUnitMetrics::pixels),
            tUnitCss(0, tUnitMetrics::pixels),
            tUnitCss(0, tUnitMetrics::pixels),
            tUnitCss(0, tUnitMetrics::pixels),
            false);
        AddChildren(m_ScrollView);
        m_HorzScrollBar = nullptr;
        
        m_HorzScrollBar = new tScrollBar(sId + "_H",
            tDisplay::Bottom,
            tUnitCss(0, tUnitMetrics::pixels),
            tUnitCss(0, tUnitMetrics::pixels),
            tUnitCss(0, tUnitMetrics::pixels),
            tUnitCss(20, tUnitMetrics::pixels),
            false);
        AddChildren(m_HorzScrollBar);
        
        m_VertScrollBar = new tScrollBar(sId + "_V",
                tDisplay::Right,
                tUnitCss(0, tUnitMetrics::pixels),
                tUnitCss(0, tUnitMetrics::pixels),
                tUnitCss(20, tUnitMetrics::pixels),
                tUnitCss(0, tUnitMetrics::pixels),
                false);
        AddChildren(m_VertScrollBar);

        if (m_HorzScrollBar != nullptr) {
            m_HorzScrollBar->Receptor(m_ScrollView);
            m_ScrollView->HorzScrollBar(m_HorzScrollBar);
        }
        if (m_VertScrollBar != nullptr) {
            m_VertScrollBar->Receptor(m_ScrollView);
            m_VertScrollBar->IsArrow(true);
            m_VertScrollBar->Page(100);
            m_ScrollView->VertScrollBar(m_VertScrollBar);
        }
    }

    tScroll::~tScroll() {}

    tString tScroll::InternalClass() { return("Scroll"); }

    tScrollView* tScroll::ScrollView() { return(m_ScrollView); }
};
