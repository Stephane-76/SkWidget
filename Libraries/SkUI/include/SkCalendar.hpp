//=============================================================================
// SKWidget Calendar
/**
 * @page Calendar
 * @par
 * @par Component for managment of date  
 */
 //=============================================================================
#ifndef Calendar_hpp
#define Calendar_hpp


#include "SkWidget.hpp"
#include "SkDelegateText.hpp"
#include "SkFormatCss.hpp"
#include "SkSignal.hpp"

#include <SkApplication.hpp>

using namespace SkRoot;
using namespace std::chrono;


namespace SkUI {
	// Calendar Item ==========================================================
	class tCalendarItem : public tVirtualClass {
	private:
		tBool			m_Empty;
		tClassDate		m_Date;
	public:
		typedef vector<tCalendarItem*> SkCalendarItemVector;
	public:
		tCalendarItem();

		tBool Empty();
		void Clear();
		
		void Date(tClassDate sDate);
		tClassDate Date();
	};

	class tCalendar;
	
	// Visitor Calendar========================================================
	class tVisitorCalendar : public tVisitor {
	protected:
		tDelegateCss   m_DelegateCss;
		tDelegateText  m_DelegateText;
		tString			m_LastSpeudoClass;
	public:
		tVisitorCalendar();

		void SetFormat(tCalendar* sSender, tString wSpeudoClass);

		virtual void onPrePaint(tCalendar* sSender, tCalendarItem* sMenuItem, SkCanvas* sCanvas, SkRect sRect, tTypeSelect sTypeSelect);
		// The item paint is not the widget paint. Keep the base overload visible.
		using tVisitor::onPaint;
		virtual void onPaint(tCalendar* sSender, tCalendarItem* sCalendarItem, SkCanvas* sCanvas, SkRect sRect, tTypeSelect sTypeSelect);
		virtual void onItemChange(tCalendar* sSender, tCalendarItem* sCalendarItem);
		virtual void onClick(tCalendar* sSender, tCalendarItem* sCalendarItem, SkScalar sX, SkScalar sY);
	};

	// Calendar================================================================
	class tCalendar : public tWidget {
	protected:
		virtual tString InternalClass() override;
	private:
		tVisitorCalendar	m_VisitorDefault;
		SkSize				m_ItemSize;
		tInt				m_Cursor;
		tInt				m_Hover;
		tInt				m_FirstCursor;
		tInt				m_LastCursor;
		tInt				m_Year;
		tInt				m_Month;

		tCalendarItem::SkCalendarItemVector m_ItemVector;
	
		tInt ReturnIndexMouse(SkScalar sX, SkScalar sY);
		tInt CellUnder(SkScalar sX, SkScalar sY);
		// Tell the visitor which day is selected.
		void NotifySelection();

		tVisitorCalendar* GetVisitor();
	public:
		// Emitted when the selected day changes, after the visitor's onItemChange.
		// Not emitted for an empty cell.
		tSignal<tCalendar*, tCalendarItem*> ItemChanged;
		// Emitted when the user picks a day: mouse released on it, or Enter.
		// ItemChanged also fires on layout and arrows; this one only on a choice.
		tSignal<tCalendar*, tCalendarItem*> ItemActivated;

		tCalendar();
		tCalendar(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);

		virtual ~tCalendar();

		// Typed visitor. Hides tWidget::Visitor so a foreign visitor class is a compile error.
		void Visitor(tVisitorCalendar* sVisitor);
		tVisitorCalendar* Visitor();

		void SetYearMonth(tInt sYear, tInt sMonth);
		tInt Year();
		tInt Month();

		void onInit();

		inline tInt CalendarIndex(tInt sRow, tInt sCol);

		tCalendarItem* CalendarItem(tInt sRow, tInt sCol);
		// Day under the cursor. Null when the cursor is on an empty cell or unset.
		tCalendarItem* SelectedItem();

		virtual void ApplyFormat() override;
		virtual void DropHoverFormat() override;

		virtual tBool onMouseDown(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
		virtual tBool onMouseMove(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;
		virtual tBool onMouseUp(SkScalar sX, SkScalar  sY, skui::ModifierKey sModifierKey) override;

		virtual tBool onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) override;

		virtual void onPaint(SkCanvas* sCanvas) override;
	};



} // end of namespace SkUI

#endif
