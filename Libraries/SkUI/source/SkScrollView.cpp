//=============================================================================
// SkScroll Element Scroll
/**
 * @page SkScroll
 * @par
 * @par SkScroll defines the Scroll
 */
 //! Class ancestor of all classes
//=============================================================================
#include "../include/SkScrollView.hpp"
#include "../include/SkWindow.hpp"
#include "../include/SkDelegateText.hpp"
#include <cmath>
namespace SkUI {

    namespace {
        const SkScalar k_DefaultScrollBarSize = 12;
        const SkScalar k_WheelStep = 20;
        // Space kept between the focused widget and the viewport edge.
        const SkScalar k_EnsureVisibleMargin = 8;
        // Rubber band: how far the content can be pulled past an edge, how much
        // of each delta is kept near the edge, and the spring-back per tick.
        const SkScalar k_MaxOverscroll = 160;
        const SkScalar k_OverscrollResistance = 0.5f;
        const SkScalar k_BounceDamping = 0.85f;
        const double   k_BounceTick = 0.016;
        // No scroll event for that long: the gesture is over, the band may return.
        const tLong    k_ScrollIdleMs = 60;
        // Momentum events absorbed by the band when a fling reaches an edge.
        const tInt     k_MomentumPushes = 6;
    }

    tScrollView::tScrollView() : tWidget(), 
        m_Accelerometer(),
        m_VertScrollBar(nullptr),
        m_HorzScrollBar(nullptr),
        m_ScrollBarSize(k_DefaultScrollBarSize),
        m_Viewport{ 0,0,0,0 },
        m_PosScroll{ 0, 0 }, 
        m_SizeScroll{ 0,0 }, 
        m_Overscroll{ 0, 0 },
        m_ScrollGesture(false),
        m_MomentumPushes(0),
        m_LastWheelMag(0),
        m_LastScrollTime(),
        m_BounceTime(),
        m_LastPosition{ 0,0 }, 
        m_MouseDown(false) {
        m_Accelerometer.Widget(this);
        // Children stack at their natural height. The dock layout would stretch
        // a block child to the viewport and leave nothing to scroll.
        Layout(tLayout::Block);
        CreateScrollBars();
    }

    tScrollView::tScrollView(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidth, tUnitCss sUnitHeight, bool sFocusable) :
        SkUI::tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidth, sUnitHeight, sFocusable),
        m_Accelerometer(),
        m_VertScrollBar(nullptr),
        m_HorzScrollBar(nullptr),
        m_ScrollBarSize(k_DefaultScrollBarSize),
        m_Viewport{ 0,0,0,0 },
        m_PosScroll{ 0, 0 }, 
        m_SizeScroll{ 0,0 }, 
        m_Overscroll{ 0, 0 },
        m_ScrollGesture(false),
        m_MomentumPushes(0),
        m_LastWheelMag(0),
        m_LastScrollTime(),
        m_BounceTime(),
        m_LastPosition{ 0,0 }, 
        m_MouseDown(false) {
        m_Accelerometer.Widget(this);
        Layout(tLayout::Block);
        CreateScrollBars();
        // Size of Widget
        SizeScroll(sUnitWidth, sUnitHeight);
    }

    tScrollView::~tScrollView() {}

    void tScrollView::CreateScrollBars() {
        // The bars are fixed children: pinned to the viewport, out of the flow,
        // painted over the content. Hidden until the content overflows.
        m_VertScrollBar = new tScrollBar(Id() + "_V", tDisplay::Right,
            tUnitCss(0, tUnitMetrics::pixels), tUnitCss(0, tUnitMetrics::pixels),
            tUnitCss(m_ScrollBarSize, tUnitMetrics::pixels), tUnitCss(0, tUnitMetrics::pixels), false);
        m_VertScrollBar->Fixed(true);
        m_VertScrollBar->Visible(false);
        m_VertScrollBar->IsArrow(false);
        m_VertScrollBar->Step(k_WheelStep);
        m_VertScrollBar->Receptor(this);
        AddChildren(m_VertScrollBar);

        m_HorzScrollBar = new tScrollBar(Id() + "_H", tDisplay::Bottom,
            tUnitCss(0, tUnitMetrics::pixels), tUnitCss(0, tUnitMetrics::pixels),
            tUnitCss(0, tUnitMetrics::pixels), tUnitCss(m_ScrollBarSize, tUnitMetrics::pixels), false);
        m_HorzScrollBar->Fixed(true);
        m_HorzScrollBar->Visible(false);
        m_HorzScrollBar->IsArrow(false);
        m_HorzScrollBar->Step(k_WheelStep);
        m_HorzScrollBar->Receptor(this);
        AddChildren(m_HorzScrollBar);
    }

    void tScrollView::VertScrollBar(tScrollBar* sScrollBar) {
        if (m_VertScrollBar == sScrollBar) return;
        // Drop the built-in bar when an external one takes over.
        if ((m_VertScrollBar != nullptr) && (m_VertScrollBar->Parent() == this)) {
            DeleteChildren(m_VertScrollBar);
            delete m_VertScrollBar;
        }
        m_VertScrollBar = sScrollBar;
        if (m_VertScrollBar != nullptr) m_VertScrollBar->Receptor(this);
    }
    tScrollBar* tScrollView::VertScrollBar() { return(m_VertScrollBar); }

    void tScrollView::HorzScrollBar(tScrollBar* sScrollBar) {
        if (m_HorzScrollBar == sScrollBar) return;
        if ((m_HorzScrollBar != nullptr) && (m_HorzScrollBar->Parent() == this)) {
            DeleteChildren(m_HorzScrollBar);
            delete m_HorzScrollBar;
        }
        m_HorzScrollBar = sScrollBar;
        if (m_HorzScrollBar != nullptr) m_HorzScrollBar->Receptor(this);
    }
    tScrollBar* tScrollView::HorzScrollBar() { return(m_HorzScrollBar); }

    void tScrollView::ScrollBarSize(SkScalar sSize) { m_ScrollBarSize = sSize; }
    SkScalar tScrollView::ScrollBarSize() { return(m_ScrollBarSize); }

    void tScrollView::SizeScroll(tUnitCss sUnitWidth, tUnitCss sUnitHeight) {
        m_SizeScroll.fX = sUnitWidth.Pixels() * Zoom();
        m_SizeScroll.fY = sUnitHeight.Pixels() * Zoom();
        ResetScrollBar();
    }

    SkPoint tScrollView::MaxScroll() {
        // The viewport is the widget until the first layout places the bars.
        SkRect wViewport = m_Viewport.isEmpty() ? LocalBounds() : m_Viewport;
        SkPoint wMax{ m_SizeScroll.fX - wViewport.fRight, m_SizeScroll.fY - wViewport.fBottom };
        if (wMax.fX < 0) wMax.fX = 0;
        if (wMax.fY < 0) wMax.fY = 0;
        return(wMax);
    }

    void tScrollView::ResetScrollPos() {
        SkPoint wMax = MaxScroll();
        if (m_PosScroll.fX > wMax.fX) m_PosScroll.fX = wMax.fX;
        if (m_PosScroll.fY > wMax.fY) m_PosScroll.fY = wMax.fY;
        if (m_PosScroll.fX < 0) m_PosScroll.fX = 0;
        if (m_PosScroll.fY < 0) m_PosScroll.fY = 0;
    }

    void tScrollView::CancelOverscroll() {
        m_Overscroll = SkPoint{ 0, 0 };
        m_MomentumPushes = 0;
        m_LastWheelMag = 0;
    }

    void tScrollView::ScrollAxis(SkScalar& sPos, SkScalar& sOver, SkScalar sMax, SkScalar sDelta) {
        if (sDelta == 0) return;
        // Already past an edge and pulling back: the band shortens first, one for one.
        if (((sOver > 0) && (sDelta < 0)) || ((sOver < 0) && (sDelta > 0))) {
            SkScalar wBack = (fabs(sDelta) < fabs(sOver)) ? sDelta : -sOver;
            sOver += wBack;
            sDelta -= wBack;
            if (sDelta == 0) return;
        }
        // Inside the range: plain scroll up to the edge.
        if (sOver == 0) {
            SkScalar wNew = sPos + sDelta;
            if ((wNew >= 0) && (wNew <= sMax)) {
                sPos = wNew;
                return;
            }
            SkScalar wEdge = (wNew < 0) ? 0 : sMax;
            sDelta = wNew - wEdge;
            sPos = wEdge;
        }
        // Past the edge: the further the band, the less each delta stretches it.
        SkScalar wMax = k_MaxOverscroll * Zoom();
        SkScalar wRoom = 1 - fabs(sOver) / wMax;
        if (wRoom < 0) wRoom = 0;
        sOver += sDelta * k_OverscrollResistance * wRoom;
        if (sOver > wMax) sOver = wMax;
        if (sOver < -wMax) sOver = -wMax;
    }

    tBool tScrollView::StepOverscroll() {
        if ((m_Overscroll.fX == 0) && (m_Overscroll.fY == 0)) return(false);
        std::chrono::steady_clock::time_point wNow = std::chrono::steady_clock::now();
        // The band holds while the fingers are down, or while events still arrive.
        tLong wIdle = std::chrono::duration_cast<std::chrono::milliseconds>(wNow - m_LastScrollTime).count();
        if (m_ScrollGesture || (wIdle < k_ScrollIdleMs)) {
            m_BounceTime = wNow;
            return(true);
        }
        // Time based: the same curve whatever the tick rate of the machine.
        double wElapsed = std::chrono::duration<double>(wNow - m_BounceTime).count();
        m_BounceTime = wNow;
        if (wElapsed < 0) wElapsed = 0;
        SkScalar wFactor = SkScalar(pow(double(k_BounceDamping), wElapsed / k_BounceTick));
        m_Overscroll.fX *= wFactor;
        m_Overscroll.fY *= wFactor;
        if (fabs(m_Overscroll.fX) < 0.5f) m_Overscroll.fX = 0;
        if (fabs(m_Overscroll.fY) < 0.5f) m_Overscroll.fY = 0;
        InvalidateSelf();
        return((m_Overscroll.fX != 0) || (m_Overscroll.fY != 0));
    }

    void tScrollView::EnsureVisible(tWidget* sDescendant) {
        if ((sDescendant == nullptr) || !sDescendant->Visible()) return;
        SkRect wViewport = m_Viewport.isEmpty() ? LocalBounds() : m_Viewport;
        // Widget rect in the viewport frame: the global offsets differ by the
        // positions along the path, current scroll of this view included.
        SkPoint wOrigin;
        SkPoint wCorner;
        PointChildToGlobal(0, 0, wOrigin);
        sDescendant->PointChildToGlobal(0, 0, wCorner);
        SkRect wRect = SkRect::MakeXYWH(wCorner.fX - wOrigin.fX, wCorner.fY - wOrigin.fY, sDescendant->Size().fX, sDescendant->Size().fY);
        SkScalar wMargin = k_EnsureVisibleMargin * Zoom();
        wRect.outset(wMargin, wMargin);

        SkPoint wDelta{ 0, 0 };
        // The bottom edge first, then the top: a widget larger than the viewport shows its start.
        if (wRect.fBottom > wViewport.fBottom) wDelta.fY = wRect.fBottom - wViewport.fBottom;
        if (wRect.fTop - wDelta.fY < wViewport.fTop) wDelta.fY = wRect.fTop - wViewport.fTop;
        if (wRect.fRight > wViewport.fRight) wDelta.fX = wRect.fRight - wViewport.fRight;
        if (wRect.fLeft - wDelta.fX < wViewport.fLeft) wDelta.fX = wRect.fLeft - wViewport.fLeft;
        if ((wDelta.fX == 0) && (wDelta.fY == 0)) return;

        CancelOverscroll();
        m_PosScroll.fX += wDelta.fX;
        m_PosScroll.fY += wDelta.fY;
        ResetScrollPos();
        ResetScrollBar();
        InvalidateSelf();
    }

    void tScrollView::ReadXML(tXmlNode* sNode) {
        tWidget::ReadXML(sNode);
        // The bars were created before the id was known.
        if ((m_VertScrollBar != nullptr) && (m_VertScrollBar->Parent() == this)) m_VertScrollBar->Id(Id() + "_V");
        if ((m_HorzScrollBar != nullptr) && (m_HorzScrollBar->Parent() == this)) m_HorzScrollBar->Id(Id() + "_H");
        if (sNode->Attribute("scrollbar-size") != nullptr) {
            ScrollBarSize(SkScalar(atof(sNode->Attribute("scrollbar-size"))));
        }
    }

    void tScrollView::Properties(vector<tPropertyDesc>& sList) {
        tWidget::Properties(sList);
        AddProperty(sList, "scrollbar-size", "Scroll", tPropertyKind::Number);
    }

    tBool tScrollView::PropertyText(const tChar* sName, tString& sValue) {
        if (tWidget::PropertyText(sName, sValue)) {
            return true;
        }
        if (tString(sName != nullptr ? sName : "") == "scrollbar-size") {
            tStringStream wStream;
            wStream << ScrollBarSize();
            sValue = wStream.str();
            return true;
        }
        return false;
    }

    tBool tScrollView::SetPropertyText(const tChar* sName, const tString& sValue) {
        if (tString(sName != nullptr ? sName : "") == "scrollbar-size") {
            ScrollBarSize(SkScalar(atof(sValue.c_str())));
            return true;
        }
        return tWidget::SetPropertyText(sName, sValue);
    }

    void tScrollView::MeasureContent() {
        tVectorWidget wChildren;
        RenumOrder(wChildren);
        SkScalar wRight = 0;
        SkScalar wBottom = 0;
        for (auto wChild : wChildren) {
            if (!wChild->InFlow()) {
                continue;
            }
            SkScalar wEdgeX = wChild->Position().fX + wChild->Size().fX;
            SkScalar wEdgeY = wChild->Position().fY + wChild->Size().fY;
            if (wEdgeX > wRight) wRight = wEdgeX;
            if (wEdgeY > wBottom) wBottom = wEdgeY;
        }
        m_SizeScroll.fX = wRight;
        m_SizeScroll.fY = wBottom;
    }

    void tScrollView::ApplyFormat() {
        // First pass: the flow children take the whole padding rect.
        tWidget::ApplyFormat();
        // The viewport is the widget. The scrollable size is the laid-out children.
        // A bar steals its thickness from the viewport, which may make the other
        // axis overflow too, so the layout is repeated until the set of bars is stable.
        tBool wOwnVert = (m_VertScrollBar != nullptr) && (m_VertScrollBar->Parent() == this);
        tBool wOwnHorz = (m_HorzScrollBar != nullptr) && (m_HorzScrollBar->Parent() == this);
        SkScalar wBar = m_ScrollBarSize * Zoom();
        SkRect wViewport = m_Padding;
        tBool wVert = false;
        tBool wHorz = false;
        for (tInt wPass = 0; wPass < 3; wPass++) {
            MeasureContent();
            tBool wNeedVert = wOwnVert && (m_SizeScroll.fY > wViewport.fBottom + 0.5f);
            tBool wNeedHorz = wOwnHorz && (m_SizeScroll.fX > wViewport.fRight + 0.5f);
            if ((wNeedVert == wVert) && (wNeedHorz == wHorz)) break;
            // A bar only appears here: a narrower viewport never removes the need for it.
            wVert = wVert || wNeedVert;
            wHorz = wHorz || wNeedHorz;
            wViewport = m_Padding;
            if (wVert) wViewport.fRight -= wBar;
            if (wHorz) wViewport.fBottom -= wBar;
            if (wViewport.fRight < wViewport.fLeft) wViewport.fRight = wViewport.fLeft;
            if (wViewport.fBottom < wViewport.fTop) wViewport.fBottom = wViewport.fTop;
            LayoutChildren(wViewport);
        }
        m_Viewport = wViewport;
        PlaceScrollBars(wVert, wHorz);
        CancelOverscroll();
        ResetScrollPos();
        ResetScrollBar();
    }

    void tScrollView::PlaceScrollBars(tBool sVert, tBool sHorz) {
        SkScalar wBar = m_ScrollBarSize * Zoom();
        if ((m_VertScrollBar != nullptr) && (m_VertScrollBar->Parent() == this)) {
            m_VertScrollBar->Visible(sVert);
            if (sVert) {
                // tScrollBar::Position(SkScalar) hides the widget placement overload.
                m_VertScrollBar->tWidget::Position(SkPoint{ m_Viewport.fRight, m_Viewport.fTop });
                m_VertScrollBar->onResize(wBar, m_Viewport.height());
            }
        }
        if ((m_HorzScrollBar != nullptr) && (m_HorzScrollBar->Parent() == this)) {
            m_HorzScrollBar->Visible(sHorz);
            if (sHorz) {
                m_HorzScrollBar->tWidget::Position(SkPoint{ m_Viewport.fLeft, m_Viewport.fBottom });
                m_HorzScrollBar->onResize(m_Viewport.width(), wBar);
            }
        }
    }

    tString tScrollView::InternalClass() { return("scrollview"); }

    SkPoint tScrollView::ScrollPos() {  
        // Children move opposite to the scroll offset. The band adds its stretch.
        return(SkPoint{ -(m_PosScroll.fX + m_Overscroll.fX), -(m_PosScroll.fY + m_Overscroll.fY) });
    }

    void tScrollView::ResetScrollBar() {
        // The thumb spans the visible part: total is the content, page the viewport.
        SkRect wViewport = m_Viewport.isEmpty() ? LocalBounds() : m_Viewport;
        if (m_HorzScrollBar != nullptr) {
            m_HorzScrollBar->Total(m_SizeScroll.fX);
            m_HorzScrollBar->Page(wViewport.fRight);
            m_HorzScrollBar->Position(m_PosScroll.fX);
        }
        if (m_VertScrollBar != nullptr) {
            m_VertScrollBar->Total(m_SizeScroll.fY);
            m_VertScrollBar->Page(wViewport.fBottom);
            m_VertScrollBar->Position(m_PosScroll.fY);
        }
    }

    void tScrollView::onPaint(SkCanvas* sCanvas) {
        // Background and border only. The children are offset by ScrollPos in DelegatePaint.
        tWidget::onPaint(sCanvas);
    }
    tBool tScrollView::onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) {
        tWidget::onMouseDown(sX, sY, sKey);
        m_MouseDown = true;
        m_LastPosition = SkPoint{ sX,sY };
        tWidget::Window()->Capture(this);
        m_Accelerometer.Down(m_LastPosition);
        return(true);
    }

    tBool tScrollView::onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) {
        tWidget::onMouseMove(sX, sY, sKey);
        if (m_MouseDown) {
            // Keep Last Position
            SkPoint wDiff = SkPoint{ m_LastPosition.fX - sX,m_LastPosition.fY - sY };
            m_LastPosition = SkPoint{ sX, sY };
        
            // Calculate diff
            m_PosScroll.fX += wDiff.fX;
            m_PosScroll.fY += wDiff.fY;
         
            ResetScrollPos();

            m_Accelerometer.Move(m_LastPosition);
            ResetScrollBar();
            InvalidateSelf();
        }
        return(true);
    }

    tBool tScrollView::onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sKey) {
        tWidget::onMouseUp(sX, sY, sKey);
        // A mouse-up without our mouse-down (a modal or menu closed on the
        // down, the up fell through) must not start an inertia from stale data.
        if (!m_MouseDown) {
            return(true);
        }
        m_MouseDown = false;
        m_LastPosition = SkPoint{ sX, sY };
        m_Accelerometer.Up(m_LastPosition);
        InvalidateSelf();
        return(true);
    }

    tBool tScrollView::onMouseWheel(SkScalar sDelta, skui::ModifierKey sModifierKey) {
        // Single-axis wheel: one notch along Y, or along X with Shift.
        if (sDelta == 0) return(false);
        return(onMouseScroll(0, sDelta, false, tScrollPhase::None, sModifierKey));
    }

    tBool tScrollView::onMouseScroll(SkScalar sDeltaX, SkScalar sDeltaY, tBool sPixels, tScrollPhase sPhase, skui::ModifierKey sModifierKey) {
        // Gesture state, used by the rubber band.
        switch (sPhase) {
        case tScrollPhase::Began: m_ScrollGesture = true; m_MomentumPushes = 0; m_LastWheelMag = 0; break;
        case tScrollPhase::Ended: m_ScrollGesture = false; break;
        case tScrollPhase::MomentumEnded: m_MomentumPushes = 0; break;
        default: break;
        }
        tBool wMomentum = (sPhase == tScrollPhase::MomentumBegan) || (sPhase == tScrollPhase::MomentumChanged);
        // Like a browser: a fling that hits an edge stretches the band for a few
        // events (the impact), then the rest of its momentum is dropped.
        if (wMomentum && (m_MomentumPushes >= k_MomentumPushes)) return(true);

        // Same convention as tMenu and tListBox: a positive delta moves down the content.
        // A wheel notch is a fixed step; a trackpad or Magic Mouse gives pixels.
        SkScalar wDeltaX = sDeltaX;
        SkScalar wDeltaY = sDeltaY;
        if (!sPixels) {
            wDeltaX = (sDeltaX > 0) ? k_WheelStep : (sDeltaX < 0) ? -k_WheelStep : 0;
            wDeltaY = (sDeltaY > 0) ? k_WheelStep : (sDeltaY < 0) ? -k_WheelStep : 0;
        }
        // Shift turns a vertical wheel into a horizontal scroll.
        tBool wShift = (static_cast<tInt>(sModifierKey) & static_cast<tInt>(skui::ModifierKey::kShift)) != 0;
        if (wShift && (wDeltaX == 0)) {
            wDeltaX = wDeltaY;
            wDeltaY = 0;
        }
        if ((wDeltaX == 0) && (wDeltaY == 0)) {
            // A phase-only event: the band may start its way back on the next tick.
            if ((m_Overscroll.fX != 0) || (m_Overscroll.fY != 0)) Window()->AddTimer(this, tDuration(k_BounceTick));
            return(true);
        }
        // No gesture end in the browser: a flick keeps sending wheel events
        // after the fingers lift, each one smaller. They used to refresh the
        // idle clock, so the band stayed out until that stream died (late,
        // most visible when coming back to the top-left). A shrinking stream
        // is that tail: drop it and let the spring start.
        SkScalar wMag = fabs(wDeltaX) + fabs(wDeltaY);
        tBool wOver = (m_Overscroll.fX != 0) || (m_Overscroll.fY != 0);
        tBool wInward = ((m_Overscroll.fX != 0) && ((wDeltaX * m_Overscroll.fX) < 0))
            || ((m_Overscroll.fY != 0) && ((wDeltaY * m_Overscroll.fY) < 0));
        if (sPixels && wOver && !m_ScrollGesture && !wMomentum && !wInward
            && (m_MomentumPushes >= k_MomentumPushes) && (wMag <= m_LastWheelMag + 0.5f)) {
            Window()->AddTimer(this, tDuration(k_BounceTick));
            return(true);
        }
        m_LastScrollTime = std::chrono::steady_clock::now();

        SkPoint wMax = MaxScroll();
        if (!sPixels) {
            // A wheel mouse has no gesture: plain clamped scroll, no band.
            CancelOverscroll();
            m_PosScroll.fX += wDeltaX;
            m_PosScroll.fY += wDeltaY;
            ResetScrollPos();
        } else {
            // The band only stretches on an axis that scrolls at all.
            if (wMax.fX > 0) ScrollAxis(m_PosScroll.fX, m_Overscroll.fX, wMax.fX, wDeltaX);
            if (wMax.fY > 0) ScrollAxis(m_PosScroll.fY, m_Overscroll.fY, wMax.fY, wDeltaY);
            tBool wStretched = (m_Overscroll.fX != 0) || (m_Overscroll.fY != 0);
            if (wStretched) {
                if (wMomentum) {
                    m_MomentumPushes++;
                } else if (sPixels && !m_ScrollGesture && (wMag + 0.75f < m_LastWheelMag)) {
                    m_MomentumPushes++;
                } else if (sPixels && !m_ScrollGesture && (wMag > m_LastWheelMag + 2) && (wMag > m_LastWheelMag * 1.25f)) {
                    // A clearly stronger pull is the finger again, not the tail.
                    m_MomentumPushes = 0;
                }
                if (sPixels) m_LastWheelMag = wMag;
                Window()->AddTimer(this, tDuration(k_BounceTick));
            } else if (sPixels) {
                m_MomentumPushes = 0;
                m_LastWheelMag = 0;
            }
        }
        ResetScrollBar();
        InvalidateSelf();
        return(true);
    }


    tBool tScrollView::onResize(SkScalar sWidth, SkScalar sHeight) {
        tWidget::onResize(sWidth, sHeight);
        ResetScrollBar();
        
        return(true);
    };

    void tScrollView::onTimer() {
        // One timer per widget: the drag inertia and the rubber band share it.
        tBool wInertia = false;
        if (m_Accelerometer.Active()) {
            wInertia = m_Accelerometer.Step();
        }
        tBool wBounce = StepOverscroll();
        if (wBounce) {
            // Step() drops the timer when the inertia ends: keep it for the band.
            Window()->AddTimer(this, tDuration(k_BounceTick));
        } else if (!wInertia) {
            Window()->DeleteTimer(this);
        }
    }

    
    void tScrollView::onScrollVertical(tWidget* sSender, SkScalar& sPosition) {
        CancelOverscroll();
        m_PosScroll.fY = sPosition;
        ResetScrollPos();
        InvalidateSelf();
    }
    void tScrollView::onScrollHorizontal(tWidget* sSender, SkScalar& sPosition) {
        CancelOverscroll();
        m_PosScroll.fX = sPosition;
        ResetScrollPos();
        InvalidateSelf();
    }

    void tScrollView::onInertia(SkScalar sX, SkScalar sY) {
        m_PosScroll.fX -= sX;
        m_PosScroll.fY -= sY;
        ResetScrollPos();
        ResetScrollBar();
        InvalidateSelf();
    };
    


};
