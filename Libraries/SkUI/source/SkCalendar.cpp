#include "../include/SkCalendar.hpp"

#include "../include/SkWindow.hpp"

#define USE_PATH
namespace SkUI {
    // SkCalendar Item =======================================================
    tCalendarItem::tCalendarItem() : tVirtualClass(), m_Empty(true), m_Date() {}

    tBool tCalendarItem::Empty() { return(m_Empty); }
    void tCalendarItem::Clear() { m_Empty = true; }

    void tCalendarItem::Date(tClassDate sDate) { m_Date = sDate; m_Empty = false; }
    tClassDate tCalendarItem::Date() { return(m_Date); }

    // SkCalendar Visitor ====================================================
    tVisitorCalendar::tVisitorCalendar() : tVisitor(), m_LastSpeudoClass() {}

    void tVisitorCalendar::SetFormat(tCalendar* sSender, tString wSpeudoClass) {
        m_DelegateCss.InitFormat(tWindow::Instance()->FormatRoot(), sSender->StyleClass(), sSender->StyleId() + "." + wSpeudoClass, wSpeudoClass);
        m_DelegateCss.Inherit(sSender->Format());
    }

    void tVisitorCalendar::onPrePaint(tCalendar* sSender, tCalendarItem* sCalendarItem, SkCanvas* sCanvas, SkRect sRect, tTypeSelect sTypeSelect) {
        tString wSelectCss = "root";
        switch (sTypeSelect) {
        case SkUI::tTypeSelect::Normal: wSelectCss = "root"; break;
        case SkUI::tTypeSelect::Select: wSelectCss = "active"; break;
        case SkUI::tTypeSelect::Hover: wSelectCss = "hover"; break;
        default:
            break;
        }
        m_DelegateCss.Inherit(sSender->Format());
        if (m_LastSpeudoClass != wSelectCss) {
            /*tFormatCss* wFormat =*/ m_DelegateCss.SetFormat(tWindow::Instance()->FormatRoot(), wSelectCss);
            m_LastSpeudoClass = wSelectCss;
        }
        m_DelegateCss.SetMarginBorderAndPadding(sRect, sSender->Zoom());
        // .calendar.item is optional. The day number uses the calendar format.
        tFormatCss* wTextFormat = m_DelegateCss.Format();
        if (wTextFormat == nullptr) {
            wTextFormat = sSender->Format();
        }
        m_DelegateText.SetFormat(wTextFormat, sSender->Zoom());

        sCanvas->save();
        m_DelegateCss.DrawBorder(sCanvas);
        sCanvas->restore();
    }

    void tVisitorCalendar::onPaint(tCalendar* sSender, tCalendarItem* sCalendarItem, SkCanvas* sCanvas, SkRect sRect, tTypeSelect sTypeSelect) {
        tStringStream wStream;
        tInt wDay;
        tInt wMonth;
        tInt wYear;
        if (!sCalendarItem->Empty()) {
            sCalendarItem->Date().YearMonthDay(wYear, wMonth, wDay);
            wStream << wDay;

            tString wText = wStream.str();
            SkScalar* wCharSize = (SkScalar*)tApplication::Instance()->AllocTemporary(sizeof(SkScalar) * wText.length());
            SkScalar wTotalSize;

            m_DelegateText.Rect(m_DelegateCss.PaddingRect());
            m_DelegateText.GetTextRunAdvances(wText, wCharSize, wTotalSize);
            m_DelegateText.DrawText(sCanvas, wText);
        }

    }

    void tVisitorCalendar::onItemChange(tCalendar* sSender, tCalendarItem* sCalendarItem) {}

    void tVisitorCalendar::onClick(tCalendar* sSender, tCalendarItem* sCalendarItem, SkScalar sX, SkScalar sY) {

    }
    
    tInt const wNbRow = 5;
    tInt const wNbCol = 6;

    // SkCalendar =============================================================
    // A calendar with no chosen month shows the month of today.
    static void FillCurrentMonth(tCalendar* sCalendar) {
        tClassDate wToday(tClassDate::Now());
        sCalendar->SetYearMonth(wToday.Year(), wToday.Month());
    }

    tCalendar::tCalendar() : tWidget(), 
        m_Cursor(0),
        m_Hover(-1),
        m_FirstCursor(0),
        m_LastCursor(0),
        m_Year(0),
        m_Month(0) {
        FillCurrentMonth(this);
    }

    tCalendar::tCalendar(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) : 
        SkUI::tWidget(sId,sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable), 
        m_Cursor(0),
        m_Hover(-1),
        m_FirstCursor(0),
        m_LastCursor(0),
        m_Year(0),
        m_Month(0) {
        FillCurrentMonth(this);
    }

    tCalendar::~tCalendar() {
        for (auto wItem : m_ItemVector) {
            delete(wItem);
        }
    }

    tString tCalendar::InternalClass() { return("calendar"); }

    void tCalendar::Visitor(tVisitorCalendar* sVisitor) { tWidget::Visitor(sVisitor); }
    tVisitorCalendar* tCalendar::Visitor() { return(dynamic_cast<tVisitorCalendar*>(m_Visitor)); }

    tVisitorCalendar* tCalendar::GetVisitor() {
        tVisitorCalendar* wVisitor = dynamic_cast<tVisitorCalendar*>(m_Visitor);
        if (wVisitor == nullptr) {
            return(&m_VisitorDefault);
        }
        return(wVisitor);
    }

    void tCalendar::SetYearMonth(tInt sYear, tInt sMonth) {
        while (sMonth < 1) {
            sMonth += 12;
            sYear--;
        }
        while (sMonth > 12) {
            sMonth -= 12;
            sYear++;
        }
        m_Year = sYear;
        m_Month = sMonth;
        if (m_ItemVector.empty()) {
            onInit();
        }
        // Drop the previous month. A shorter month must not keep the old days.
        for (auto wItem : m_ItemVector) {
            wItem->Clear();
        }
        tClassDate wDate(sYear, sMonth, 1);
        tInt wDayOfWeek = wDate.DayWeek();
        switch (wDayOfWeek) {
        case 0: wDayOfWeek = 6; break; // Sunday (last) 
        default: wDayOfWeek--;
        }
        tInt wRow = 0;
        tInt wCol = wDayOfWeek;
        m_Cursor = wDayOfWeek;
        m_FirstCursor = m_Cursor;
        tBool wDone = false;
        while ((wRow <= wNbRow) && !wDone) {
            while (wCol <= wNbCol) {
                if (wDate.Month() != sMonth) {
                    wDone = true;
                    break;
                }
                m_LastCursor= CalendarIndex(wRow,wCol);
                tCalendarItem* wCalendarItem = CalendarItem(wRow, wCol);
                wCalendarItem->Date(wDate);
                wCol++;
                wDate=wDate+1;
            }
            wRow++;
            wCol = 0;
        }
        InvalidateSelf();
        NotifySelection();
    }

    tInt tCalendar::Year() { return m_Year; }
    tInt tCalendar::Month() { return m_Month; }


    void tCalendar::onInit() {
        for (tInt wRow = 0; wRow <= wNbRow; wRow++) {
            for (tInt wCol = 0; wCol <= wNbCol; wCol++) {
                m_ItemVector.push_back(new tCalendarItem());
            }
        }
    }
    tInt tCalendar::CalendarIndex(tInt sRow, tInt sCol) {
        return((sRow * (wNbCol + 1)) + sCol);
    }

    tCalendarItem* tCalendar::CalendarItem(tInt sRow, tInt sCol) {
        if (m_ItemVector.size() == 0) onInit();
        return(m_ItemVector[CalendarIndex(sRow,sCol)]);
    }

    tInt tCalendar::ReturnIndexMouse(SkScalar sX, SkScalar sY) {
        SkRect wContent = m_DelegateCss.PaddingRect();
        SkRect wRect = wContent;
        for (tInt wRow = 0; wRow <= wNbRow; wRow++) {
            wRect.fTop = wContent.fTop + m_ItemSize.fHeight * wRow;
            wRect.fBottom = wRect.fTop + m_ItemSize.fHeight;
            for (tInt wCol = 0; wCol <= wNbCol; wCol++) {
                wRect.fLeft = wContent.fLeft + m_ItemSize.fWidth * wCol;
                wRect.fRight = wRect.fLeft + m_ItemSize.fWidth;
                if (((sX > wRect.fLeft) && (sX < wRect.fRight)) &&
                    ((sY > wRect.fTop) && (sY < wRect.fBottom))) {
                    tInt wIndex = CalendarIndex(wRow, wCol);
                    if (wIndex < m_FirstCursor) wIndex = m_FirstCursor;
                    if (wIndex > m_LastCursor) wIndex = m_LastCursor;
                    return(wIndex);
                }
            }
        }
        if ((sX>Width()) || (sY>Height())) return(m_LastCursor);
        return(m_FirstCursor);
    }

    void tCalendar::ApplyFormat() {
        tWidget::ApplyFormat();
    
        tVisitorCalendar* wVisitorCalendar = GetVisitor();
        wVisitorCalendar->SetFormat(this, "item");

        m_DelegateCss.SetMarginBorderAndPadding(this);
        // Calculate sie of Item
        SkRect wRect = m_DelegateCss.PaddingRect();
        m_ItemSize.fWidth = wRect.width() / (wNbCol+1);
        m_ItemSize.fHeight = wRect.height() / (wNbRow+1);
        NotifySelection();
    };

    tCalendarItem* tCalendar::SelectedItem() {
        if ((m_Cursor < 0) || (m_Cursor >= tInt(m_ItemVector.size()))) {
            return(nullptr);
        }
        tCalendarItem* wItem = m_ItemVector[m_Cursor];
        if ((wItem == nullptr) || wItem->Empty()) {
            return(nullptr);
        }
        return(wItem);
    }

    void tCalendar::NotifySelection() {
        tCalendarItem* wItem = SelectedItem();
        if (wItem == nullptr) {
            return;
        }
        GetVisitor()->onItemChange(this, wItem);
        ItemChanged.Emit(this, wItem);
    }

    // -1 when the pointer is outside the day grid.
    tInt tCalendar::CellUnder(SkScalar sX, SkScalar sY) {
        SkRect wContent = m_DelegateCss.PaddingRect();
        if (sX < wContent.fLeft || sX > wContent.fRight || sY < wContent.fTop || sY > wContent.fBottom) {
            return -1;
        }
        return ReturnIndexMouse(sX, sY);
    }

    void tCalendar::DropHoverFormat() {
        tWidget::DropHoverFormat();
        if (m_Hover != -1) {
            m_Hover = -1;
            InvalidateSelf();
        }
    }

    tBool tCalendar::onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        tWidget::onMouseDown(sX, sY, sModifierKey);
        tInt wCell = CellUnder(sX, sY);
        if (wCell >= 0) {
            m_Cursor = wCell;
            NotifySelection();
        }
        Window()->Capture(this);
        InvalidateSelf();
        return(true);
    };

    tBool tCalendar::onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        tWidget::onMouseMove(sX, sY, sModifierKey);
        tInt wCell = CellUnder(sX, sY);
        tBool wChanged = false;
        if ((Window()->Capture() == this) && (wCell >= 0) && (m_Cursor != wCell)) {
            m_Cursor = wCell;
            wChanged = true;
            NotifySelection();
        }
        if (m_Hover != wCell) {
            m_Hover = wCell;
            wChanged = true;
        }
        if (wChanged) {
            InvalidateSelf();
        }
        return(true);
    };

    tBool tCalendar::onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) {
        tWidget::onMouseUp(sX, sY, sModifierKey);
        Window()->Capture(nullptr);
        NotifySelection();
        // Released on the selected day: that is the choice.
        tCalendarItem* wItem = SelectedItem();
        if ((wItem != nullptr) && (CellUnder(sX, sY) == m_Cursor)) {
            ItemActivated.Emit(this, wItem);
        }
        return(true);
    };

    tBool tCalendar::onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) {
        tBool wOk = false;

        if (sState == skui::InputState::kDown) {
            switch (sKey) {
            case skui::Key::kOK: {
                tCalendarItem* wItem = SelectedItem();
                if (wItem != nullptr) {
                    ItemActivated.Emit(this, wItem);
                    return(true);
                }
                break;
            }
            case  skui::Key::kEscape: {
                break;
            }
            case skui::Key::kLeft: {
                if (m_Cursor > m_FirstCursor)  m_Cursor--;
                wOk = true;
                break;
            }
            case skui::Key::kRight: {
                if (m_Cursor < m_LastCursor)  m_Cursor++;
                wOk = true;
                break;
            }
            case  skui::Key::kDown: {
                m_Cursor+= (wNbCol + 1);
                if (m_Cursor > m_LastCursor) m_Cursor = m_LastCursor;
                wOk = true;
                break;
            }
            case  skui::Key::kUp: {
                m_Cursor -= (wNbCol + 1);
                if (m_Cursor < m_FirstCursor) m_Cursor = m_FirstCursor;
                wOk = true;
                break;
            }
            default: break;
            }
        }
        if (wOk) {
            InvalidateSelf();
            NotifySelection();
        }
        return(wOk);
    }

    void tCalendar::onPaint(SkCanvas* sCanvas) {
        tWidget::onPaint(sCanvas);
        tTypeSelect wTypeSelect = tTypeSelect::Normal;
        tVisitorCalendar* wVisitor = GetVisitor();
        SkRect wContent = m_DelegateCss.PaddingRect();
        SkRect wRect = wContent;
        for (tInt wRow = 0; wRow <= wNbRow; wRow++) {
            wRect.fTop = wContent.fTop + m_ItemSize.fHeight * wRow;
            wRect.fBottom = wRect.fTop + m_ItemSize.fHeight;
            for (tInt wCol = 0; wCol <= wNbCol; wCol++) {
                wRect.fLeft = wContent.fLeft + m_ItemSize.fWidth * wCol;
                wRect.fRight = wRect.fLeft + m_ItemSize.fWidth;
                if (m_Cursor == CalendarIndex(wRow,wCol)) {
                    wTypeSelect = tTypeSelect::Select;
                } else if (m_Hover == CalendarIndex(wRow, wCol)) {
                    wTypeSelect = tTypeSelect::Hover;
                } else {
                    wTypeSelect = tTypeSelect::Normal;
                }
                wVisitor->onPrePaint(this, CalendarItem(wRow, wCol), sCanvas, wRect, wTypeSelect);
                wVisitor->onPaint(this, CalendarItem(wRow, wCol), sCanvas, wRect, wTypeSelect);
            }
        }
    }

}; // end of name space SkUI
