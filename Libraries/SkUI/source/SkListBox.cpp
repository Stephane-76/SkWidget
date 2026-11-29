//=============================================================================
// SKWidget ListBox
/**
 * @page SkListBox
 * @par
 * @par SkListBox  for List of string 
 */
 //! Class ancestor of all classes
//=============================================================================

#include "../include/SkListBox.hpp"
#include "../include/SkWindow.hpp"

#include <algorithm>
#include <vector>


namespace SkUI {

    // List Box Item ==========================================================
    tListBoxItem::tListBoxItem() : tClass(), m_Label(""), m_Svg(""), m_Object(nullptr) {}
    tListBoxItem::tListBoxItem(tString sLabel, tVirtualClass* sObject) : tClass(), m_Label(sLabel), m_Svg(""), m_Object(sObject) {}

    tListBoxItem::~tListBoxItem() {
        if (m_Object != nullptr) { delete(m_Object); }
    };
   
    tString tListBoxItem::Label() { return(m_Label); }
    void tListBoxItem::Svg(tString sKey) { m_Svg = sKey; }
    tString tListBoxItem::Svg() { return(m_Svg); }
    tVirtualClass* tListBoxItem::Object() { return(m_Object); }
   
    // Visitor ListBox =======================================================
    tVisitorListBox::tVisitorListBox() : tVisitor() {};

    void tVisitorListBox::SetFormat(tListBox* sSender, tString wSpeudoClass) {
		m_DelegateCss.InitFormat(tWindow::Instance()->FormatRoot(), sSender->StyleClass(), sSender->StyleId() + "." + wSpeudoClass, wSpeudoClass);
        m_DelegateCss.Inherit(sSender->Format());
    }

    SkScalar tVisitorListBox::GetItemSize(tListBox* sSender, tListBoxItem* sListBoxItem, tTypeSelect sTypeSelect) {
        tString wSelectCss = "root";
        switch (sTypeSelect) {
        case SkUI::tTypeSelect::Normal: wSelectCss = "root"; break;
        case SkUI::tTypeSelect::Select: wSelectCss = "active"; break;
        case SkUI::tTypeSelect::Hover: wSelectCss = "hover"; break;
        default:
            break;
        }
        m_DelegateCss.Inherit(sSender->Format());
        tFormatCss* wFormat = m_DelegateCss.SetFormat(tWindow::Instance()->FormatRoot(), wSelectCss);
        m_DelegateCss.SetMarginBorderAndPadding(sSender->PaddingRect(), sSender->Zoom());
        m_DelegateText.SetFormat(wFormat, sSender->Zoom());
        SkScalar wHeight = onGetItemSize(sSender, sListBoxItem, sTypeSelect);
        return(wHeight + m_DelegateCss.MarginBorderPaddingHeight());

    }
    void tVisitorListBox::Paint(tListBox* sSender, tListBoxItem* sListBoxItem, SkCanvas* sCanvas, SkRect sRect, tTypeSelect sTypeSelect) {
        onPrePaint(sSender, sListBoxItem, sCanvas, sRect, sTypeSelect);
        onPaint(sSender, sListBoxItem, sCanvas, m_DelegateCss.PaddingRect(), sTypeSelect);
    }

    SkScalar tVisitorListBox::onGetItemSize(tListBox* sSender, tListBoxItem* sListBoxItem, tTypeSelect sTypeSelect) {
        // FontSize() is already in layout pixels. Measure the line so the row tracks the font.
        tString wLabel = sListBoxItem->Label();
        SkScalar wHeight = m_DelegateText.FontSize();
        if (!wLabel.empty()) {
            SkScalar wAdvance = 0;
            m_DelegateText.GetTextRunAdvances(wLabel, nullptr, wAdvance);
            if (m_DelegateText.TextHeight() > wHeight) {
                wHeight = m_DelegateText.TextHeight();
            }
        }
        return(wHeight);
    }

    void tVisitorListBox::onPrePaint(tListBox* sSender, tListBoxItem* sListBoxItem, SkCanvas* sCanvas, SkRect sRect, tTypeSelect sTypeSelect) {
        m_DelegateCss.SetMarginBorderAndPadding(sRect, sSender->Zoom());
        sCanvas->save();
        m_DelegateCss.DrawBorder(sCanvas);
        sCanvas->restore();
    }

    void tVisitorListBox::onPaint(tListBox* sSender, tListBoxItem* sListBoxItem, SkCanvas* sCanvas, SkRect sRect, tTypeSelect sTypeSelect) {
        tString wText = sListBoxItem->Label();
        SkRect wTextRect = sRect;
        // The image sits in a square on the left. ItemPaint draws it; the label starts after.
        if (sListBoxItem->Svg() != "") {
            SkScalar wSide = wTextRect.height();
            if (wSide > wTextRect.width()) {
                wSide = wTextRect.width();
            }
            // Icons stay 24px. A tall row must not stretch them.
            SkScalar wMax = 24 * sSender->Zoom();
            if (wMax < 1) {
                wMax = 24;
            }
            if (wSide > wMax) {
                wSide = wMax;
            }
            SkScalar wTop = wTextRect.fTop + (wTextRect.height() - wSide) * 0.5f;
            SkRect wIcon = SkRect::MakeXYWH(wTextRect.fLeft, wTop, wSide, wSide);
            wTextRect.fLeft = wIcon.fRight + 4;
            if (wTextRect.fLeft > wTextRect.fRight) {
                wTextRect.fLeft = wTextRect.fRight;
            }
            if (sSender->ItemPaint.Empty()) {
                tWindow* wWindow = sSender->Window();
                if (wWindow != nullptr) {
                    wWindow->ResourceRoot()->PaintSvg(sListBoxItem->Svg(), sCanvas, wIcon);
                }
            }
        }
        sSender->ItemPaint.Emit(sSender, sListBoxItem, sCanvas, sRect);
        SkScalar* wCharSize = (SkScalar*)tApplication::Instance()->AllocTemporary(sizeof(SkScalar) * wText.length());
        SkScalar wTotalSize;

        m_DelegateText.Rect(wTextRect);
        m_DelegateText.GetTextRunAdvances(wText, wCharSize, wTotalSize);
        m_DelegateText.DrawText(sCanvas, wText);
    }
    void tVisitorListBox::onItemChange(tListBox* sSender, tListBoxItem* sListBoxItem) {}
        
    // ListBox Widget =========================================================
    tListBox::tListBox() : 
        tWidget(), 
        m_Top(0), 
        m_Bottom(0), 
        m_Select(0),
        m_Multi(false),
        m_ScrollHorzPosition(0),
        m_ScrollHorzSize(0),
        m_VertScrollBar(nullptr),
        m_HorzScrollBar(),
        m_LastClickIndex(-1) {}

    tListBox::tListBox(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) : 
        SkUI::tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable), 
        m_Top(0), 
        m_Bottom(0), 
        m_Select(0),
        m_Multi(false), 
        m_ScrollHorzPosition(0),
        m_ScrollHorzSize(0),
        m_VertScrollBar(nullptr),
        m_HorzScrollBar(),
        m_LastClickIndex(-1) {}

    tListBox::~tListBox() {
        for (auto wListBoxItem : m_ListBoxItem) {
            delete(wListBoxItem);
        }
    }

    tString tListBox::InternalClass() { return("listbox"); }

    void tListBox::Visitor(tVisitorListBox* sVisitor) { tWidget::Visitor(sVisitor); }
    tVisitorListBox* tListBox::Visitor() { return(dynamic_cast<tVisitorListBox*>(m_Visitor)); }

    void tListBox::Select(tInt sIndex) {
        if ((sIndex == m_Select) && m_Extra.empty()) {
            return;
        }
        m_Extra.clear();
        m_Select = sIndex;
        NotifySelection();
    }

    void tListBox::SelectIndex(tInt sIndex) {
        if (ListBoxItem(sIndex) == nullptr) {
            return;
        }
        Select(sIndex);
    }

    tInt tListBox::SelectIndex() { return(m_Select); }

    tInt tListBox::SelectionCount() {
        if ((m_Select < 0) || (ListBoxItem(m_Select) == nullptr)) {
            return tInt(m_Extra.size());
        }
        return tInt(m_Extra.size()) + 1;
    }

    tInt tListBox::SelectionAt(tInt sAt) {
        if ((m_Select >= 0) && (ListBoxItem(m_Select) != nullptr)) {
            if (sAt == 0) {
                return m_Select;
            }
            --sAt;
        }
        if ((sAt < 0) || (sAt >= tInt(m_Extra.size()))) {
            return -1;
        }
        return m_Extra[sAt];
    }

    void tListBox::SetHighlighted(const std::vector<tInt>& sIndices, tInt sPrimary) {
        m_Extra.clear();
        for (tInt wIndex : sIndices) {
            if ((wIndex != sPrimary) && (ListBoxItem(wIndex) != nullptr)) {
                m_Extra.push_back(wIndex);
            }
        }
        if ((sPrimary >= 0) && (ListBoxItem(sPrimary) != nullptr)) {
            m_Select = sPrimary;
        } else if (m_Extra.empty()) {
            m_Select = -1;
        } else {
            m_Select = m_Extra.back();
            m_Extra.pop_back();
        }
        InvalidateSelf();
    }

    void tListBox::ToggleIndex(tInt sIndex) {
        if (ListBoxItem(sIndex) == nullptr) {
            return;
        }
        if (sIndex == m_Select) {
            if (m_Extra.empty()) {
                m_Select = -1;
            } else {
                m_Select = m_Extra.back();
                m_Extra.pop_back();
            }
        } else {
            const auto wFound = std::find(m_Extra.begin(), m_Extra.end(), sIndex);
            if (wFound != m_Extra.end()) {
                m_Extra.erase(wFound);
            } else if (m_Select < 0) {
                m_Select = sIndex;
            } else {
                m_Extra.push_back(m_Select);
                m_Select = sIndex;
            }
        }
        NotifySelection();
        InvalidateSelf();
    }

    void tListBox::SelectRange(tInt sIndex) {
        if (ListBoxItem(sIndex) == nullptr) {
            return;
        }
        const tInt wAnchor = (m_Select >= 0) ? m_Select : sIndex;
        const tInt wFrom = std::min(wAnchor, sIndex);
        const tInt wTo = std::max(wAnchor, sIndex);
        m_Extra.clear();
        for (tInt wIndex = wFrom; wIndex <= wTo; ++wIndex) {
            if (wIndex != sIndex) {
                m_Extra.push_back(wIndex);
            }
        }
        m_Select = sIndex;
        NotifySelection();
        InvalidateSelf();
    }

    void tListBox::RevealSelect() {
        if ((m_Select < 0) || (ListBoxItem(m_Select) == nullptr)) {
            return;
        }
        if (m_Select < m_Top) {
            m_Top = m_Select;
        }
        // GetTopByBottom is the first row that still shows sPosition.
        tInt wTop = GetTopByBottom(m_Select);
        if (wTop > m_Top) {
            m_Top = wTop;
        }
        if (m_VertScrollBar != nullptr) {
            m_VertScrollBar->Position(m_Top);
        }
        InvalidateSelf();
    }

    void tListBox::NotifySelection() {
        tListBoxItem* wItem = ListBoxItem(m_Select);
        // A multi list can drop its last row: the owner still hears it, with a null item.
        if ((wItem == nullptr) && !m_Multi) {
            return;
        }
        if (wItem != nullptr) {
            GetVisitor()->onItemChange(this, wItem);
        }
        ItemChanged.Emit(this, wItem);
    }

    void tListBox::Activate() {
        tListBoxItem* wItem = ListBoxItem(m_Select);
        if (wItem == nullptr) {
            return;
        }
        ItemActivated.Emit(this, wItem);
    }

    void tListBox::ReadXML(tXmlNode* sNode) {
        tWidget::ReadXML(sNode);
        for (tXmlNode* wItem = sNode->FirstChild(); wItem != nullptr; wItem = wItem->Next()) {
            if (wItem->Name() == "item") {
                AddItem(wItem->AttributeString("text"), nullptr);
                if (!m_ListBoxItem.empty()) {
                    m_ListBoxItem.back()->Svg(wItem->AttributeString("svg"));
                }
            }
        }
        AddVertScrollBar();
    }

    tBool tListBox::XmlChildrenConsumed() { return true; }

    tVisitorListBox* tListBox::GetVisitor() {
        tVisitorListBox* wVisitor = dynamic_cast<tVisitorListBox*>(m_Visitor);
        if (wVisitor == nullptr) {
            return(&m_VisitorDefault);
        }
        return(wVisitor);
    }

    tInt tListBox::GetTopByBottom(tInt sPosition) {
        tVisitorListBox* wVisitorListBox = GetVisitor();
        SkScalar wBottom = ClientPadding().height();
        tInt wIndex = sPosition;
        SkScalar wLastGood = wIndex;
        while ((wIndex >= 0) && (wBottom > 0)) {
            tListBoxItem* wListBoxItem = ListBoxItem(wIndex);
            SkScalar wItemSize = wVisitorListBox->GetItemSize(this, wListBoxItem, tTypeSelect::Normal);
            if (wBottom > wItemSize) wLastGood = wIndex;
            wBottom -= wItemSize;
            wIndex--;
        }
        return(wLastGood);

    }
    SkRect tListBox::ClientPadding() {
        // A row fills the box inside the list border. List padding stays on the text, not around the row.
        SkRect wBorder = m_DelegateCss.BorderRect();
        SkRect wInner = m_DelegateCss.MarginRect();
        wInner.fLeft += wBorder.fLeft;
        wInner.fTop += wBorder.fTop;
        wInner.fRight -= wBorder.fRight;
        wInner.fBottom -= wBorder.fBottom;
        if (wInner.fRight < wInner.fLeft) wInner.fRight = wInner.fLeft;
        if (wInner.fBottom < wInner.fTop) wInner.fBottom = wInner.fTop;
        if (m_VertScrollBar != nullptr && m_VertScrollBar->Visible() && m_VertScrollBar->Width() > 0) {
            SkScalar wBarLeft = m_VertScrollBar->tWidget::Position().fX;
            if (wBarLeft > wInner.fLeft && wBarLeft < wInner.fRight) wInner.fRight = wBarLeft;
        }
        if (m_HorzScrollBar != nullptr && m_HorzScrollBar->Visible() && m_HorzScrollBar->Height() > 0) {
            SkScalar wBarTop = m_HorzScrollBar->tWidget::Position().fY;
            if (wBarTop > wInner.fTop && wBarTop < wInner.fBottom) wInner.fBottom = wBarTop;
        }
        return(wInner);
    }


    void tListBox::AddItem(tString sLabel, tVirtualClass* sObject) {
        m_ListBoxItem.push_back(new tListBoxItem(sLabel, sObject));
        // Items added after layout still need a bar. An empty box has no height yet.
        if (ClientPadding().height() > 0) {
            SetScrollBar();
        }
    }

    void tListBox::ClearItems() {
        for (auto wListBoxItem : m_ListBoxItem) {
            delete(wListBoxItem);
        }
        m_ListBoxItem.clear();
        m_Top = 0;
        m_Bottom = 0;
        m_Select = 0;
        m_Extra.clear();
        m_LastClickIndex = -1;
        if (m_VertScrollBar != nullptr) {
            m_VertScrollBar->Visible(false);
        }
        InvalidateSelf();
    }

    tInt tListBox::ItemCount() { return(tInt(m_ListBoxItem.size())); }

    tListBoxItem* tListBox::ListBoxItem(tInt sIndex) {
        if ((sIndex >= 0) && (sIndex < m_ListBoxItem.size())) {
            return(m_ListBoxItem[sIndex]);
        }
        return(nullptr);
    }

    tInt tListBox::ReturnPosMouse(SkRect& sRect,SkScalar sX,SkScalar sY) {
        // Get Call Back ======================================================
        tVisitorListBox* wVisitorListBox = GetVisitor();
        SkRect wPaddingRect = ClientPadding();
        tInt wIndex = m_Top;
        sRect = wPaddingRect;
        SkScalar wPos = sRect.fTop;
        SkScalar wSizeItem = 0;
        tListBoxItem* wListBoxItem = ListBoxItem(wIndex++);
        tTypeSelect wTypeSelect = tTypeSelect::Normal;
#ifdef _DEBUG
        cout << "ReturnPosMouse  X=" << sX << " Y=" << sY;
        cout << "=================================================" << endl;
#endif // _DEBUG
        // Loop on items
        while (wListBoxItem != nullptr) {
            if ((wIndex - 1 == m_Select) || (std::find(m_Extra.begin(), m_Extra.end(), wIndex - 1) != m_Extra.end())) {
                wTypeSelect = tTypeSelect::Select;
            } else {
                wTypeSelect = tTypeSelect::Normal;
            }
            
            wSizeItem = wVisitorListBox->GetItemSize(this, wListBoxItem, wTypeSelect);

            sRect.fTop = wPos;
            wPos += wSizeItem;
            sRect.fBottom = wPos;
#ifdef _DEBUG
            cout << "Position " << (wIndex - 1) << " X=" << sX << " Y=" << sY;
            cout << " SizeItem= " << wSizeItem << " Rect " << sRect.fTop << ":" << sRect.fBottom << endl;
#endif // _DEBUG
            if (((sY > sRect.fTop) && (sY < sRect.fBottom)) &&
                ((sX > sRect.fLeft) && (sX < sRect.fRight))) {
                return(wIndex-1);
            }

            if (wPos > wPaddingRect.fBottom) {
                m_Bottom = wIndex - 1;
                return(-1);
            }

            wListBoxItem = ListBoxItem(wIndex++);
        }
        return(-1);
    };


    void tListBox::AddHorzScrollBar() {
        m_HorzScrollBar = new tScrollBar(m_Id + "_H",
            tDisplay::Bottom,
            tUnitCss(0, tUnitMetrics::pixels),
            tUnitCss(0, tUnitMetrics::pixels),
            tUnitCss(0, tUnitMetrics::pixels),
            tUnitCss(20, tUnitMetrics::pixels),
            false);
        AddChildren(m_HorzScrollBar);
        m_HorzScrollBar->Receptor(this);
    }
    void tListBox::AddVertScrollBar() {
        m_VertScrollBar = new tScrollBar(m_Id + "_V",
            tDisplay::Right,
            tUnitCss(0, tUnitMetrics::pixels),
            tUnitCss(0, tUnitMetrics::pixels),
            tUnitCss(20, tUnitMetrics::pixels),
            tUnitCss(0, tUnitMetrics::pixels),
            false);
        AddChildren(m_VertScrollBar);
        m_VertScrollBar->Receptor(this);
        m_VertScrollBar->IsArrow(false);
    }

    void tListBox::SetScrollBar() {
        if (m_VertScrollBar != nullptr) {
            const tInt wCount = ItemCount();
            // First row index that still shows the last item. 0 means every row fits.
            const tInt wMaxTop = (wCount > 0) ? GetTopByBottom(wCount - 1) : 0;
            if (wMaxTop > 0) {
                const SkScalar wPage = std::max(SkScalar(1), SkScalar(wCount - wMaxTop));
                m_VertScrollBar->Visible(true);
                // Size the bar before the thumb math, which reads its pixel track.
                PlaceScrollBars();
                m_VertScrollBar->Step(1);
                m_VertScrollBar->Page(wPage);
                m_VertScrollBar->Total(wMaxTop + wPage);
                if (m_Top > wMaxTop) m_Top = wMaxTop;
                if (m_Top < 0) m_Top = 0;
                m_VertScrollBar->Position(m_Top);
            }
            else {
                m_VertScrollBar->Visible(false);
                m_Top = 0;
            }
        }
        if (m_HorzScrollBar != nullptr) {
            if (m_ScrollHorzSize != 0) {
                SkScalar wPage = m_HorzScrollBar->Page();
                m_HorzScrollBar->Step(5);
                m_HorzScrollBar->Total(m_ScrollHorzSize + wPage);
                m_HorzScrollBar->Position(0);
            }  else {
                m_HorzScrollBar->Visible(false);
            }
        }
    }

    void tListBox::ScrollHorzPosition(SkScalar sValue) { m_ScrollHorzPosition = sValue;   }
    SkScalar tListBox::ScrollHorzPosition() {  return(m_ScrollHorzPosition);  }

    void tListBox::ScrollHorzSize(SkScalar sValue) { m_ScrollHorzSize = sValue; }
    SkScalar tListBox::ScrollHorzSize() { return(m_ScrollHorzSize); }


    void tListBox::ApplyFormat() {
        tWidget::ApplyFormat();
        //tFormatCss* wFormat = m_DelegateCss.Format();

        tVisitorListBox* wVisitorListBox = dynamic_cast<tVisitorListBox*>(m_Visitor);
        if (wVisitorListBox != nullptr) {
            wVisitorListBox->SetFormat(this,"item");
        }  else {
            m_VisitorDefault.SetFormat(this, "item");
        }
        SetScrollBar();
        PlaceScrollBars();
    };

    void tListBox::PlaceScrollBars() {
        SkRect wBorder = m_DelegateCss.BorderRect();
        SkRect wInner = m_DelegateCss.MarginRect();
        wInner.fLeft += wBorder.fLeft;
        wInner.fTop += wBorder.fTop;
        wInner.fRight -= wBorder.fRight;
        wInner.fBottom -= wBorder.fBottom;
        SkScalar wInset = 2 * Zoom();
        if (wInner.width() <= wInset * 2 || wInner.height() <= wInset * 2) return;
        auto wPlace = [&](tScrollBar* sBar, tBool sVertical) {
            if (sBar == nullptr || !sBar->Visible()) return;
            sBar->IsArrow(false);
            if (sVertical) {
                SkScalar wWidth = 10 * Zoom();
                SkScalar wX = wInner.fRight - wInset - wWidth;
                SkScalar wY = wInner.fTop + wInset;
                SkScalar wHeight = wInner.height() - wInset * 2;
                if (wX < wInner.fLeft) wX = wInner.fLeft;
                if (wHeight < 0) wHeight = 0;
                SkPoint wPos{ wX, wY };
                sBar->tWidget::Position(wPos);
                sBar->onResize(wWidth, wHeight);
            } else {
                SkScalar wHeight = 10 * Zoom();
                SkScalar wX = wInner.fLeft + wInset;
                SkScalar wY = wInner.fBottom - wInset - wHeight;
                SkScalar wWidth = wInner.width() - wInset * 2;
                if (wY < wInner.fTop) wY = wInner.fTop;
                if (wWidth < 0) wWidth = 0;
                SkPoint wPos{ wX, wY };
                sBar->tWidget::Position(wPos);
                sBar->onResize(wWidth, wHeight);
            }
        };
        wPlace(m_VertScrollBar, true);
        wPlace(m_HorzScrollBar, false);
    }

    tBool tListBox::onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        tWidget::onMouseDown(sX, sY, sModifierKey);
        SkRect wRect;
        tInt wSelect = ReturnPosMouse(wRect, sX, sY);
        if (wSelect != -1) {
            const tInt wMod = static_cast<tInt>(sModifierKey);
            const bool wCommand = ((wMod & static_cast<tInt>(skui::ModifierKey::kCommand)) != 0)
                    || ((wMod & static_cast<tInt>(skui::ModifierKey::kControl)) != 0);
            const bool wShift = (wMod & static_cast<tInt>(skui::ModifierKey::kShift)) != 0;
            if (m_Multi && wCommand) {
                ToggleIndex(wSelect);
            } else if (m_Multi && wShift) {
                SelectRange(wSelect);
            } else {
                Select(wSelect);
            }
            InvalidateSelf();
            // Second press on the same item within the delay is a double-click.
            const std::chrono::milliseconds wDoubleClickDelay(400);
            std::chrono::steady_clock::time_point wNow = std::chrono::steady_clock::now();
            if ((wSelect == m_LastClickIndex) && ((wNow - m_LastClickTime) <= wDoubleClickDelay)) {
                m_LastClickIndex = -1;
                Activate();
            } else {
                m_LastClickIndex = wSelect;
                m_LastClickTime = wNow;
            }
        }
        return(true);
    };

    tBool tListBox::onMouseWheel(SkScalar sDelta, skui::ModifierKey sModifierKey) {
        const tInt wCount = ItemCount();
        const tInt wMaxTop = (wCount > 0) ? GetTopByBottom(wCount - 1) : 0;
        // Rows that fit stay put. The wheel then does not change the highlight.
        if (wMaxTop <= 0) {
            return false;
        }
        if (sDelta < 0) {
            if (m_Top < wMaxTop) m_Top += 1;
        } else if (m_Top > 0) {
            m_Top -= 1;
        }
        if (m_VertScrollBar != nullptr) {
            m_VertScrollBar->Position(m_Top);
        }
        InvalidateSelf();
        return true;
    }
    

    tBool tListBox::onChar(SkUnichar  sChar, skui::ModifierKey sModifierKey) {
        return(false);
    }

    tBool tListBox::onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) {
        tBool wOk = false;

        if (sState == skui::InputState::kDown) {
            switch (sKey) {
            case  skui::Key::kDown: {
                if (m_Select < m_ListBoxItem.size() - 1) {
                    Select(m_Select + 1);
                    if (m_Bottom < m_Select) {
                        m_Top= GetTopByBottom(m_Select);
                    }
                }  else {
                    Select(tInt(m_ListBoxItem.size() - 1));
                }
                if (m_VertScrollBar != nullptr) {
                    m_VertScrollBar->Position(m_Top);
                }
                wOk = true;
                break;
            }
            case  skui::Key::kUp: {
                if (m_Select > 0) Select(m_Select - 1);
                if (m_Select < m_Top) {
                    m_Top = m_Select;
                }
                if (m_VertScrollBar != nullptr) {
                    m_VertScrollBar->Position(m_Top);
                }
                wOk = true;
                break;
            }
            case skui::Key::kOK: {
                Activate();
                wOk = true;
                break;
            }
            case skui::Key::kRight: {
                break;
            }
            case skui::Key::kLeft: {
                break;
            }
            default: break;
            }
        }
        if (wOk) InvalidateSelf();

        return(wOk);
    }

    tBool tListBox::onResize(SkScalar sWidth, SkScalar sHeight) {
        tWidget::onResize(sWidth, sHeight);
        SetScrollBar();
        return(true);
    };


    void tListBox::onScrollVertical(tWidget* sSender, SkScalar& sPosition) {
        m_Top = sPosition;
        InvalidateSelf();
    }

    void tListBox::onScrollHorizontal(tWidget* sSender, SkScalar& sPosition) {
        m_ScrollHorzPosition = sPosition;
        InvalidateSelf();
    }


    void tListBox::onPrePaint(SkCanvas* sCanvas) {
    }

    void tListBox::onPaint(SkCanvas* sCanvas) {
        // DrawBorder clips to the padding box and would slice a row border that sits on that edge.
        sCanvas->save();
        tWidget::onPaint(sCanvas);
        sCanvas->restore();
        // Get Call Back Visitor ==============================================
        tVisitorListBox* wVisitorListBox = GetVisitor();
        
        SkRect wPaddingRect= ClientPadding();
        tInt wIndex = m_Top;
        tBool wFirst = true;
        SkRect wListBoxPaddingRect=wPaddingRect;
        // The margin box includes the list border, so the row border just inside it stays whole.
        sCanvas->clipRect(m_DelegateCss.MarginRect());

        if (m_ScrollHorzSize != 0) {
            wListBoxPaddingRect.fRight += m_ScrollHorzSize;
        }

        SkScalar wPos = wListBoxPaddingRect.fTop;
        SkScalar wSizeItem = 0;
        tListBoxItem* wListBoxItem = ListBoxItem(wIndex);
        // Loop on items
        while (wListBoxItem != nullptr) {
            tTypeSelect wTypeSelect = tTypeSelect::Normal;
            if ((wIndex == m_Select) || (std::find(m_Extra.begin(), m_Extra.end(), wIndex) != m_Extra.end())) {
                wTypeSelect = tTypeSelect::Select;
            }
            
            wSizeItem = wVisitorListBox->GetItemSize(this, wListBoxItem, wTypeSelect);

            // Stop Paint
            if ( !(wFirst) && (wPos+wSizeItem > wPaddingRect.fBottom)) {
                return;
            }
            // Set Bottom (Last totaly visible)
            m_Bottom = wIndex;


            wListBoxPaddingRect.fTop = wPos;
            wPos += wSizeItem;
            wListBoxPaddingRect.fBottom = wPos;
            if (m_ScrollHorzSize != 0) {
                sCanvas->save();
                sCanvas->translate(-m_ScrollHorzPosition, 0);
            }
            wVisitorListBox->Paint(this, wListBoxItem, sCanvas, wListBoxPaddingRect, wTypeSelect);
            if (m_ScrollHorzSize != 0) {
                sCanvas->restore();
            }


            wListBoxItem =ListBoxItem(++wIndex);
            wFirst = false;
        }
    }

}; // end of namsspace SkUI
