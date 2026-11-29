//=============================================================================
// SkScreenHome.cpp
// Home screen: the widgets live in xml/shell.xml, this file only connects them.
//=============================================================================

#include "../../include/screens/SkScreenHome.hpp"
#include "../../include/SkUIMain.hpp"

#include <SkButton.hpp>
#include <SkCalendar.hpp>
#include <SkClock.hpp>
#include <SkColorPicker.hpp>
#include <SkComboBox.hpp>
#include <SkListBox.hpp>
#include <SkMenu.hpp>
#include <SkModal.hpp>
#include <SkPopup.hpp>
#include <SkTextEditor.hpp>
#include <SkTreeView.hpp>
#include <SkUtf.hpp>

#include <iomanip>

using namespace SkRoot;

namespace SkUI {

namespace {

    // "24 October 2026" for a calendar day, empty for an empty cell.
    tString DayText(tCalendarItem* sCalendarItem) {
        if ((sCalendarItem == nullptr) || sCalendarItem->Empty()) {
            return tString();
        }
        tInt wYear = 0;
        tInt wMonth = 0;
        tInt wDay = 0;
        sCalendarItem->Date().YearMonthDay(wYear, wMonth, wDay);
        tString wMonthName;
        tLocale* wLocale = tApplication::Instance()->Locale();
        if (wLocale != nullptr) {
            wMonthName = wLocale->MonthStr(wMonth);
        }
        tStringStream wText;
        wText << wDay << " " << wMonthName << " " << wYear;
        return wText.str();
    }

    // Writes the selected day into the CalendarLabel next to the calendar.
    void ShowSelectedDay(tLabel* sLabel, tCalendarItem* sCalendarItem) {
        tString wText = DayText(sCalendarItem);
        if ((sLabel == nullptr) || wText.empty()) {
            return;
        }
        sLabel->Text(wText);
        sLabel->InvalidateSelf();
    }

    // Steps the calendar by one month. A negative step goes backward.
    void StepMonth(tCalendar* sCalendar, tInt sStep) {
        sCalendar->SetYearMonth(sCalendar->Year(), sCalendar->Month() + sStep);
    }

    // Editor text in UTF-8 without leading / trailing blanks and line breaks.
    tString TrimmedText(tTextEditor* sEditor) {
        tString wText = Utf16ToUtf8(sEditor->Text());
        const tChar* wBlanks = " \t\r\n";
        tSize wBegin = wText.find_first_not_of(wBlanks);
        if (wBegin == tString::npos) {
            return tString();
        }
        tSize wEnd = wText.find_last_not_of(wBlanks);
        return wText.substr(wBegin, wEnd - wBegin + 1);
    }

} // namespace

    tScreenHome::tScreenHome(const tString& sXmlDir) : tScreen("Home", sXmlDir + "/shell.xml", "Home") {}

    void tScreenHome::onLoad() {
        ConnectCalendar();
        ConnectToolList();
        ConnectSceneTree();
        ConnectMenuButton();
        ConnectComboBox();
        ConnectSideMenu();
        ConnectColorPicker();
        ConnectClock();
        ConnectModal();
        ConnectDatePopup();
        ConnectNavigation();
        ConnectDisabled();
    }

    // The <modal id="Confirm"> is declared on the Home screen and reused on every click.
    // Its buttons carry close="ok" / close="cancel"; Closing validates the form.
    void tScreenHome::ConnectModal() {
        tButton* wOpen = Find<tButton>("OpenModal");
        tModal* wModal = Find<tModal>("Confirm");
        if ((wOpen == nullptr) || (wModal == nullptr)) {
            return;
        }
        tWindow* wWindow = Window();
        tTextEditor* wName = Find<tTextEditor>("ConfirmName");
        wOpen->Clicked.Connect([wModal](tButton*) { wModal->Open(); });
        // Ok needs a name; Cancel always closes.
        wModal->Closing([wWindow, wName](tModal*, const tString& sAction) -> tBool {
            if (tModal::IsOk(sAction) && (wName != nullptr) && TrimmedText(wName).empty()) {
                ShowStatus(wWindow, "Modal: a name is required");
                wName->Window()->Focus(wName);
                return false;
            }
            return true;
        });
        wModal->Closed.Connect([wWindow, wName](tModal*, tString sAction) {
            tString wText = "Modal: " + sAction;
            if (tModal::IsOk(sAction) && (wName != nullptr)) {
                wText += " (" + TrimmedText(wName) + ")";
            }
            ShowStatus(wWindow, wText);
        });
    }

    // The <popup> under the Date button holds a calendar: a click on a day
    // accepts it and closes the popup, a click outside or Escape cancels.
    void tScreenHome::ConnectDatePopup() {
        tPopup* wPopup = Find<tPopup>("DatePopup");
        tCalendar* wCalendar = Find<tCalendar>("DateCalendar");
        if ((wPopup == nullptr) || (wCalendar == nullptr)) {
            return;
        }
        tWindow* wWindow = Window();
        wCalendar->ItemActivated.Connect([wPopup](tCalendar*, tCalendarItem*) {
            if (wPopup->IsOpen()) {
                wPopup->Close("ok");
            }
        });
        wPopup->Closed.Connect([wWindow, wCalendar](tModal*, tString sAction) {
            tString wText = "Date popup: " + sAction;
            if (tModal::IsOk(sAction)) {
                wText += " (" + DayText(wCalendar->SelectedItem()) + ")";
            }
            ShowStatus(wWindow, wText);
        });
    }

    void tScreenHome::ConnectCalendar() {
        tCalendar* wCalendar = Find<tCalendar>("Calendar");
        tLabel* wLabel = Find<tLabel>("CalendarLabel");
        if ((wCalendar == nullptr) || (wLabel == nullptr)) {
            return;
        }
        // The widgets live in the same subtree as the calendar, so the captured pointers stay valid.
        wCalendar->ItemChanged.Connect([wLabel](tCalendar*, tCalendarItem* sItem) {
            ShowSelectedDay(wLabel, sItem);
        });
        tButton* wPrevious = Find<tButton>("left");
        if (wPrevious != nullptr) {
            wPrevious->Clicked.Connect([wCalendar](tButton*) { StepMonth(wCalendar, -1); });
        }
        tButton* wNext = Find<tButton>("right");
        if (wNext != nullptr) {
            wNext->Clicked.Connect([wCalendar](tButton*) { StepMonth(wCalendar, 1); });
        }
    }

    // Tools list: selection and activation both report to the Status bar.
    void tScreenHome::ConnectToolList() {
        tListBox* wTools = Find<tListBox>("Tools");
        if (wTools == nullptr) {
            return;
        }
        tWindow* wWindow = Window();
        wTools->ItemChanged.Connect([wWindow](tListBox*, tListBoxItem* sItem) {
            ShowStatus(wWindow, "Tool selected: " + sItem->Label());
        });
        wTools->ItemActivated.Connect([wWindow](tListBox*, tListBoxItem* sItem) {
            ShowStatus(wWindow, "Tool activated: " + sItem->Label() + " (double-click or Enter)");
        });
    }

    // Scene tree: selection, activation and folding report to the Status bar.
    // Command-click and Shift-click highlight several items.
    void tScreenHome::ConnectSceneTree() {
        tTreeView* wTree = Find<tTreeView>("Scene");
        if (wTree == nullptr) {
            return;
        }
        wTree->Multi(true);
        tWindow* wWindow = Window();
        wTree->ItemChanged.Connect([wWindow](tTreeView* sTree, tTreeViewItem* sItem) {
            // Null when a Command-click took the last item out of the highlight.
            if (sItem == nullptr) {
                ShowStatus(wWindow, "Tree: nothing selected");
                return;
            }
            tStringStream wText;
            wText << "Tree selected: " << sItem->Label();
            if (sTree->SelectionCount() > 1) {
                wText << " (" << sTree->SelectionCount() << " items)";
            }
            ShowStatus(wWindow, wText.str());
        });
        wTree->ItemActivated.Connect([wWindow](tTreeView*, tTreeViewItem* sItem) {
            ShowStatus(wWindow, "Tree activated: " + sItem->Label() + " (double-click or Enter)");
        });
        wTree->ItemToggled.Connect([wWindow](tTreeView*, tTreeViewItem* sItem) {
            ShowStatus(wWindow, tString(sItem->Expanded() ? "Tree unfolded: " : "Tree folded: ") + sItem->Label());
        });
    }

    // The menu itself is declared in the XML under the Menu button.
    // Submenu leaves are forwarded too, so one connection covers the whole tree.
    void tScreenHome::ConnectMenuButton() {
        tButton* wMenuButton = Find<tButton>("Menu");
        if (wMenuButton == nullptr) {
            return;
        }
        tWindow* wWindow = Window();
        wMenuButton->MenuItemActivated.Connect([wWindow](tButton*, tMenuItem* sItem) {
            ShowStatus(wWindow, "Menu: " + sItem->Label());
        });
    }

    // The items are declared in the XML as <item> children of the combobox.
    void tScreenHome::ConnectComboBox() {
        tComboBox* wCombo = Find<tComboBox>("Country");
        if (wCombo == nullptr) {
            return;
        }
        tWindow* wWindow = Window();
        wCombo->SelectionChanged.Connect([wWindow](tComboBox*, tInt sIndex, tMenuItem* sItem) {
            if (sItem == nullptr) {
                ShowStatus(wWindow, "Combo: none");
                return;
            }
            ShowStatus(wWindow, "Combo: " + sItem->Label() + " (" + std::to_string(sIndex) + ")");
        });
    }

    // Inline menu declared directly in the gallery.
    void tScreenHome::ConnectSideMenu() {
        tMenu* wSideMenu = Find<tMenu>("SideMenu");
        if (wSideMenu == nullptr) {
            return;
        }
        tWindow* wWindow = Window();
        wSideMenu->ItemActivated.Connect([wWindow](tMenu*, tMenuItem* sItem) {
            ShowStatus(wWindow, "Side menu: " + sItem->Label());
        });
    }

    // The wheel reports the color under the pointer, as #RRGGBB.
    void tScreenHome::ConnectColorPicker() {
        tColorPicker* wPicker = Find<tColorPicker>("ColorPicker");
        if (wPicker == nullptr) {
            return;
        }
        tWindow* wWindow = Window();
        wPicker->Changed.Connect([wWindow](tColorPicker*, SkColor sColor) {
            tStringStream wText;
            wText << "Color: #" << std::hex << std::uppercase << std::setfill('0')
                << std::setw(2) << tInt(SkColorGetR(sColor))
                << std::setw(2) << tInt(SkColorGetG(sColor))
                << std::setw(2) << tInt(SkColorGetB(sColor)) << "\n";
            wText  << std::dec<< "rgb(" << tInt(SkColorGetR(sColor)) << ", " << tInt(SkColorGetG(sColor)) << ", " << tInt(SkColorGetB(sColor)) << ")";
            ShowStatus(wWindow, wText.str());
        });
    }

    void tScreenHome::ConnectClock() {
        tClock* wClock = Find<tClock>("Clock");
        if (wClock == nullptr) {
            return;
        }
        wClock->Zoom(0.25);
    }

    // The screen does not know the manager: it only asks for a screen by id.
    void tScreenHome::ConnectNavigation() {
        tButton* wGoSettings = Find<tButton>("GoSettings");
        if (wGoSettings == nullptr) {
            return;
        }
        wGoSettings->Clicked.Connect([this](tButton*) { Navigate.Emit(this, "Settings"); });
    }

    // Ping toggles Locked. A disabled Locked keeps the hit and ignores the click.
    void tScreenHome::ConnectDisabled() {
        tWindow* wWindow = Window();
        tButton* wPing = Find<tButton>("Ping");
        tButton* wLocked = Find<tButton>("Locked");
        if ((wPing != nullptr) && (wLocked != nullptr)) {
            wPing->Clicked.Connect([wWindow, wLocked](tButton*) {
                wLocked->Enabled(!wLocked->Enabled());
                ShowStatus(wWindow, wLocked->Enabled() ? "Locked: enabled" : "Locked: disabled");
            });
        }
        if (wLocked != nullptr) {
            wLocked->Clicked.Connect([wWindow](tButton*) { ShowStatus(wWindow, "Locked: clicked"); });
        }
    }

}
