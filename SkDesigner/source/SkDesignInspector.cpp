//=============================================================================
// SkDesignInspector.cpp
// The property list of the selected widget: build the rows, fill them, and
// write the edited fields back.
//=============================================================================
#include "../include/SkDesignInspector.hpp"
#include "../include/SkDesignMain.hpp"
#include "../include/SkDesignPick.hpp"
#include "../include/SkDesignState.hpp"
#include "../include/SkDesignUndo.hpp"

#include <SkButton.hpp>
#include <SkComboBox.hpp>
#include <SkLabel.hpp>
#include <SkPopup.hpp>
#include <SkTextEditor.hpp>
#include <SkUtf.hpp>
#include <SkWidgetFactory.hpp>
#include <SkWindow.hpp>

using namespace SkRoot;
using namespace SkFormat;

namespace SkUI {

namespace {

    tString PropertyFieldId(const tChar* sName) {
        return tString("P_") + ((sName != nullptr) ? sName : "");
    }

    // Properties that change the layout of the parent when they are written.
    const tChar* const kRelayoutNames[] = {
        "class", "display", "layout", "flex-direction", "flex-wrap", "justify-content", "align-items",
        "justify-items", "align-content", "visible", "grid-template-columns", "grid-template-rows",
        "grid-column", "grid-row"
    };

    tBool PropertyRelayout(const tPropertyDesc& sDesc) {
        if (sDesc.m_Kind == tPropertyKind::Length) {
            return true;
        }
        if (sDesc.m_Name == nullptr) {
            return false;
        }
        tString wName = sDesc.m_Name;
        for (const tChar* wRelayout : kRelayoutNames) {
            if (wName == wRelayout) {
                return true;
            }
        }
        return false;
    }

    void DestroyWidget(tWidget* sWidget) {
        if (sWidget == nullptr) {
            return;
        }
        // Unparent the caret before the child walk. The window still owns that object.
        tWindow* wWindow = tWindow::Instance();
        if (wWindow != nullptr) {
            wWindow->DetachWidget(sWidget);
        }
        while (sWidget->ChildrenCount() > 0) {
            DestroyWidget(sWidget->ChildrenAt(0));
        }
        if (sWidget->Parent() != nullptr) {
            sWidget->Parent()->DeleteChildren(sWidget);
        }
        delete sWidget;
    }

    void AddChoices(tComboBox* sCombo, const tChar* sChoices) {
        if ((sCombo == nullptr) || (sChoices == nullptr)) {
            return;
        }
        tString wAll(sChoices);
        tSize wPos = 0;
        while (wPos < wAll.size()) {
            tSize wBar = wAll.find('|', wPos);
            tString wItem = (wBar == tString::npos) ? wAll.substr(wPos) : wAll.substr(wPos, wBar - wPos);
            if (wItem != "") {
                sCombo->AddItem(wItem, nullptr);
            }
            if (wBar == tString::npos) {
                break;
            }
            wPos = wBar + 1;
        }
    }

    void ApplyProperties(tWindow* sWindow, tWidget* sWidget, tBool sRecordUndo = false);

    // The property fields in document order. A label is not a field.
    // Focus() raises a widget to the end of its parent list, so the child
    // vector is not the order on screen. m_Order still is. A closed family
    // hides the body under its title, and those fields are skipped.
    void CollectPropertyFields(tWidget* sHost, tWidget::tVectorWidget& sFields) {
        if ((sHost == nullptr) || !sHost->Visible()) {
            return;
        }
        tWidget::tVectorWidget wChildren;
        sHost->RenumOrder(wChildren);
        for (tWidget* wChild : wChildren) {
            if (wChild == nullptr) {
                continue;
            }
            if (wChild->Class() == "prop_field") {
                sFields.push_back(wChild);
            } else {
                CollectPropertyFields(wChild, sFields);
            }
        }
    }

    // Step to the previous or next property. The typed text stays until Return.
    void FocusPropertyStep(tWidget* sField, tInt sStep) {
        if ((sField == nullptr) || (sStep == 0)) {
            return;
        }
        tWindow* wWindow = sField->Window();
        if (wWindow == nullptr) {
            return;
        }
        tWidget::tVectorWidget wFields;
        CollectPropertyFields(wWindow->FindWidget<tWidget>("Properties"), wFields);
        tInt wIndex = -1;
        for (tInt wField = 0; wField < static_cast<tInt>(wFields.size()); wField++) {
            if (wFields[static_cast<size_t>(wField)] == sField) {
                wIndex = wField;
                break;
            }
        }
        if (wIndex < 0) {
            return;
        }
        tInt wNext = wIndex + sStep;
        while ((wNext >= 0) && (wNext < static_cast<tInt>(wFields.size()))) {
            tWidget* wTarget = wFields[static_cast<size_t>(wNext)];
            if ((wTarget != nullptr) && wTarget->IsEnabled() && wTarget->Focusable()) {
                DesignState().m_MovingProperty = true;
                wWindow->Focus(wTarget);
                DesignState().m_MovingProperty = false;
                return;
            }
            wNext += sStep;
        }
    }

    void RememberPropertyOrigin(tWindow* sWindow, tWidget* sWidget) {
        DesignState().m_PropertyOrigin.clear();
        if ((sWindow == nullptr) || (sWidget == nullptr)) {
            return;
        }
        tVectorPropertyDesc wList;
        sWidget->Properties(wList);
        for (const tPropertyDesc& wDesc : wList) {
            if ((wDesc.m_Kind == tPropertyKind::Enum) || (wDesc.m_Kind == tPropertyKind::Bool)) {
                continue;
            }
            tTextEditor* wEditor = sWindow->FindWidget<tTextEditor>(PropertyFieldId(wDesc.m_Name));
            if (wEditor == nullptr) {
                continue;
            }
            tString wValue;
            sWidget->PropertyText(wDesc.m_Name, wValue);
            DesignState().m_PropertyOrigin[wEditor] = Utf8ToUtf16(wValue);
        }
    }

    // Put the last loaded or committed value back into one field.
    void RestorePropertyField(tTextEditor* sEditor) {
        if (sEditor == nullptr) {
            return;
        }
        tMapPropertyOrigin::iterator wOrigin = DesignState().m_PropertyOrigin.find(sEditor);
        if ((wOrigin == DesignState().m_PropertyOrigin.end()) || (sEditor->Text() == wOrigin->second)) {
            return;
        }
        sEditor->Text(wOrigin->second);
    }

} // namespace

    void RestorePropertyFields() {
        tVectorTextEditor wEditors;
        for (const auto& wItem : DesignState().m_PropertyOrigin) {
            wEditors.push_back(wItem.first);
        }
        for (tTextEditor* wEditor : wEditors) {
            RestorePropertyField(wEditor);
        }
    }

namespace {

    // Height of a property row, of a family band, and of the gap under a box, in pixels.
    const tInt kPropertyRowHeight = 24;
    const tInt kFamilyBandHeight = 22;
    const tInt kFamilyGap = 6;

    // Families the designer has closed. The choice survives a new selection.
    tVectorString& ClosedFamilies() {
        static tVectorString sClosed;
        return sClosed;
    }

    tBool FamilyOpen(const tString& sFamily) {
        for (const tString& wName : ClosedFamilies()) {
            if (wName == sFamily) {
                return false;
            }
        }
        return true;
    }

    void FamilyOpen(const tString& sFamily, tBool sOpen) {
        tVectorString& wClosed = ClosedFamilies();
        for (tSize wIndex = 0; wIndex < wClosed.size(); wIndex++) {
            if (wClosed[wIndex] == sFamily) {
                if (sOpen) {
                    wClosed.erase(wClosed.begin() + static_cast<tVectorString::difference_type>(wIndex));
                }
                return;
            }
        }
        if (!sOpen) {
            wClosed.push_back(sFamily);
        }
    }

    // The rows sit in one body under the title. The body's height is written:
    // an auto height is measured in a box of height 0, and the frame keeps that.
    void SizeFamily(tWidget* sGroup, tBool sOpen) {
        if (sGroup == nullptr) {
            return;
        }
        tWidget* wBody = nullptr;
        for (tInt wIndex = 0; wIndex < sGroup->ChildrenCount(); wIndex++) {
            tWidget* wChild = sGroup->ChildrenAt(wIndex);
            if ((wChild != nullptr) && (wChild->Class() == "prop_body")) {
                wBody = wChild;
                break;
            }
        }
        tInt wRows = 0;
        if (wBody != nullptr) {
            for (tInt wIndex = 0; wIndex < wBody->ChildrenCount(); wIndex++) {
                tWidget* wRow = wBody->ChildrenAt(wIndex);
                if ((wRow != nullptr) && (wRow->Class() == "prop_row")) {
                    wRows++;
                }
            }
            tInt wBodyHeight = sOpen ? wRows * kPropertyRowHeight : 0;
            wBody->UnitHeight(tUnitCss(wBodyHeight, tUnitMetrics::pixels));
        }
        // The border sits outside the title and the body.
        tInt wHeight = kFamilyBandHeight + 2;
        if (sOpen) {
            wHeight += wRows * kPropertyRowHeight;
        }
        sGroup->UnitHeight(tUnitCss(wHeight, tUnitMetrics::pixels));
    }

    // Show or hide the body under the title, and mark the button.
    void ApplyFamilyOpen(tWidget* sGroup, tBool sOpen) {
        if (sGroup == nullptr) {
            return;
        }
        tWidget* wBody = nullptr;
        tButton* wFold = nullptr;
        for (tInt wIndex = 0; wIndex < sGroup->ChildrenCount(); wIndex++) {
            tWidget* wChild = sGroup->ChildrenAt(wIndex);
            if (wChild == nullptr) {
                continue;
            }
            if (wChild->Class() == "prop_body") {
                wBody = wChild;
            }
            if (wChild->Class() != "prop_head") {
                continue;
            }
            for (tInt wFoldIndex = 0; wFoldIndex < wChild->ChildrenCount(); wFoldIndex++) {
                wFold = dynamic_cast<tButton*>(wChild->ChildrenAt(wFoldIndex));
                if (wFold != nullptr) {
                    break;
                }
            }
        }
        if (wBody != nullptr) {
            wBody->Visible(sOpen);
        }
        if (wFold != nullptr) {
            wFold->Text(sOpen ? tString("-") : tString("+"));
        }
        SizeFamily(sGroup, sOpen);
        if (sGroup->Parent() != nullptr) {
            sGroup->Parent()->ApplyFormat();
        }
    }

    // Grid assistants =========================================================
    // The four grid texts stay free text. A button opens a form that writes the
    // same text the property already stores.

    tString GridTrim(const tString& sText) {
        tSize wBegin = 0;
        while ((wBegin < sText.size()) && ((sText[wBegin] == ' ') || (sText[wBegin] == '\t'))) {
            wBegin++;
        }
        tSize wEnd = sText.size();
        while ((wEnd > wBegin) && ((sText[wEnd - 1] == ' ') || (sText[wEnd - 1] == '\t'))) {
            wEnd--;
        }
        return sText.substr(wBegin, wEnd - wBegin);
    }

    tString GridNumber(SkScalar sValue) {
        if (sValue < 0) {
            sValue = 0;
        }
        tInt wWhole = static_cast<tInt>(sValue);
        if (SkScalar(wWhole) == sValue) {
            return std::to_string(wWhole);
        }
        tString wText = std::to_string(sValue);
        tSize wDot = wText.find('.');
        if (wDot != tString::npos) {
            while (!wText.empty() && (wText.back() == '0')) {
                wText.pop_back();
            }
            if (!wText.empty() && (wText.back() == '.')) {
                wText.pop_back();
            }
        }
        return wText.empty() ? tString("0") : wText;
    }

    tBool GridTracksProperty(const tString& sName) {
        return (sName == "grid-template-columns") || (sName == "grid-template-rows");
    }

    tBool GridPlaceProperty(const tString& sName) {
        return (sName == "grid-column") || (sName == "grid-row");
    }

    // One open form. The property name says which field it writes.
    struct tGridForm {
        tPopup*      m_Tracks = nullptr;
        tWidget*     m_TrackList = nullptr;
        tLabel*      m_TrackTitle = nullptr;
        tString      m_TrackProperty;
        tPopup*      m_Place = nullptr;
        tLabel*      m_PlaceTitle = nullptr;
        tComboBox*   m_PlaceMode = nullptr;
        tLabel*      m_PlaceStartLabel = nullptr;
        tLabel*      m_PlaceEndLabel = nullptr;
        tTextEditor* m_PlaceStart = nullptr;
        tTextEditor* m_PlaceEnd = nullptr;
        tString      m_PlaceProperty;
        tBool        m_Filling = false;
    };

    tGridForm& GridForm() {
        static tGridForm sForm;
        return sForm;
    }

    void TrackFields(const tGridTrack& sTrack, tString& sKind, tString& sValue) {
        sKind = "auto";
        sValue = "";
        if (sTrack.m_Kind == tGridTrack::tKind::Fr) {
            sKind = "fr";
            sValue = GridNumber(sTrack.m_Fr) + "fr";
        } else if (sTrack.m_Kind == tGridTrack::tKind::Fixed) {
            sKind = "px";
            tUnitCss wSize = sTrack.m_Size;
            sValue = wSize.Str();
            if (sValue == "") {
                sValue = "0px";
            }
        } else if (sTrack.m_Kind == tGridTrack::tKind::MinMax) {
            sKind = "minmax";
            tUnitCss wMinSize = sTrack.m_Size;
            tString wMin = sTrack.m_MinAuto ? tString("auto") : wMinSize.Str();
            tString wMax = "auto";
            if (sTrack.m_MaxKind == tGridTrack::tKind::Fr) {
                wMax = GridNumber(sTrack.m_Fr) + "fr";
            } else if (sTrack.m_MaxKind == tGridTrack::tKind::Fixed) {
                tUnitCss wMaxSize = sTrack.m_MaxSize;
                wMax = wMaxSize.Str();
            }
            sValue = wMin + ", " + wMax;
        }
    }

    // "120" becomes "120px". A unit the user already typed is kept.
    tString TrackToken(const tString& sKind, tString sValue) {
        sValue = GridTrim(sValue);
        if (sKind == "auto") {
            return "auto";
        }
        if (sKind == "fr") {
            if (sValue == "") {
                sValue = "1";
            }
            if ((sValue.size() < 2) || (sValue.compare(sValue.size() - 2, 2, "fr") != 0)) {
                sValue += "fr";
            }
            return sValue;
        }
        if (sKind == "minmax") {
            if (sValue == "") {
                sValue = "auto, 1fr";
            }
            if (sValue.compare(0, 7, "minmax(") == 0) {
                return sValue;
            }
            return "minmax(" + sValue + ")";
        }
        if (sValue == "") {
            sValue = "0";
        }
        if (sValue.find_first_not_of("0123456789.-") == tString::npos) {
            sValue += "px";
        }
        return sValue;
    }

    tTextEditor* RowEditor(tWidget* sRow) {
        if (sRow == nullptr) {
            return nullptr;
        }
        for (tInt wIndex = 0; wIndex < sRow->ChildrenCount(); wIndex++) {
            tTextEditor* wEditor = dynamic_cast<tTextEditor*>(sRow->ChildrenAt(wIndex));
            if (wEditor != nullptr) {
                return wEditor;
            }
        }
        return nullptr;
    }

    void TrackKindChanged(tComboBox* sCombo) {
        if (GridForm().m_Filling || (sCombo == nullptr)) {
            return;
        }
        tTextEditor* wValue = RowEditor(sCombo->Parent());
        if (wValue == nullptr) {
            return;
        }
        tString wKind = sCombo->SelectedLabel();
        tString wNow = GridTrim(Utf16ToUtf8(wValue->Text()));
        if (wKind == "auto") {
            wValue->Enabled(false);
            return;
        }
        wValue->Enabled(true);
        if ((wKind == "px") && ((wNow == "") || (wNow.find("fr") != tString::npos) || (wNow.find(',') != tString::npos))) {
            wValue->Text(Utf8ToUtf16("100px"));
        } else if ((wKind == "fr") && ((wNow == "") || (wNow.find("px") != tString::npos) || (wNow.find(',') != tString::npos))) {
            wValue->Text(Utf8ToUtf16("1fr"));
        } else if ((wKind == "minmax") && (wNow.find(',') == tString::npos)) {
            wValue->Text(Utf8ToUtf16("auto, 1fr"));
        }
    }

    void AddTrackRow(tWidget* sList, const tString& sKind, const tString& sValue) {
        if (sList == nullptr) {
            return;
        }
        tWidget* wRow = tWidgetFactory::CreateWidget("widget");
        if (wRow == nullptr) {
            return;
        }
        // A parent refuses a second child with the same id, and a new widget
        // has none. Every piece of the row needs its own.
        static tInt sTrack = 0;
        tString wId = tString("P_GridTrack") + std::to_string(++sTrack);
        wRow->Id(wId);
        wRow->SubClass("grid_track");
        wRow->Display(tDisplay::Top);
        wRow->UnitWidth(tUnitCss(100, tUnitMetrics::percent));
        wRow->UnitHeight(tUnitCss(28, tUnitMetrics::pixels));
        tButton* wDrop = dynamic_cast<tButton*>(tWidgetFactory::CreateWidget("button"));
        if (wDrop != nullptr) {
            wDrop->Id(wId + "Drop");
            wDrop->SubClass("prop_grid");
            wDrop->Display(tDisplay::Right);
            wDrop->UnitWidth(tUnitCss(28, tUnitMetrics::pixels));
            wDrop->UnitHeight(tUnitCss(100, tUnitMetrics::percent));
            wDrop->Text("-");
            // Hide only. Click() is still on this button, so the row stays until
            // the next time the form is filled.
            wDrop->Clicked.Connect([](tButton* sButton) {
                if ((sButton == nullptr) || (sButton->Parent() == nullptr)) {
                    return;
                }
                tWidget* wLine = sButton->Parent();
                wLine->Visible(false);
                if (wLine->Parent() != nullptr) {
                    wLine->Parent()->ApplyFormat();
                }
            });
            wRow->AddChildren(wDrop);
        }
        tComboBox* wKind = dynamic_cast<tComboBox*>(tWidgetFactory::CreateWidget("combobox"));
        if (wKind != nullptr) {
            wKind->Id(wId + "Kind");
            wKind->SubClass("prop_field");
            wKind->Display(tDisplay::Left);
            wKind->UnitWidth(tUnitCss(96, tUnitMetrics::pixels));
            wKind->UnitHeight(tUnitCss(100, tUnitMetrics::percent));
            wKind->SvgDropDown("chevron_down");
            wKind->MenuClass("menu");
            wKind->AddItem("auto", nullptr);
            wKind->AddItem("px", nullptr);
            wKind->AddItem("fr", nullptr);
            wKind->AddItem("minmax", nullptr);
            wKind->SelectionChanged.Connect([](tComboBox* sCombo, tInt, tMenuItem*) {
                TrackKindChanged(sCombo);
            });
            wRow->AddChildren(wKind);
            tInt wIndex = wKind->IndexOf(sKind);
            wKind->Select(wIndex < 0 ? 0 : wIndex);
        }
        tTextEditor* wValue = dynamic_cast<tTextEditor*>(tWidgetFactory::CreateWidget("editor"));
        if (wValue != nullptr) {
            wValue->Id(wId + "Value");
            wValue->SubClass("prop_field");
            wValue->Display(tDisplay::Client);
            wValue->Text(Utf8ToUtf16(sValue));
            wValue->Enabled(sKind != "auto");
            wRow->AddChildren(wValue);
        }
        sList->AddChildren(wRow);
    }

    void ClearTrackRows(tWidget* sList) {
        if (sList == nullptr) {
            return;
        }
        tWidget::tVectorWidget wRows;
        for (tInt wIndex = 0; wIndex < sList->ChildrenCount(); wIndex++) {
            tWidget* wChild = sList->ChildrenAt(wIndex);
            if ((wChild != nullptr) && (wChild->Class() == "grid_track")) {
                wRows.push_back(wChild);
            }
        }
        for (tWidget* wRow : wRows) {
            DestroyWidget(wRow);
        }
    }

    tString TracksFromForm() {
        tWidget* wList = GridForm().m_TrackList;
        if (wList == nullptr) {
            return tString();
        }
        tString wOut;
        for (tInt wIndex = 0; wIndex < wList->ChildrenCount(); wIndex++) {
            tWidget* wRow = wList->ChildrenAt(wIndex);
            if ((wRow == nullptr) || !wRow->Visible() || (wRow->Class() != "grid_track")) {
                continue;
            }
            tString wKind = "auto";
            for (tInt wChild = 0; wChild < wRow->ChildrenCount(); wChild++) {
                tComboBox* wCombo = dynamic_cast<tComboBox*>(wRow->ChildrenAt(wChild));
                if (wCombo != nullptr) {
                    wKind = wCombo->SelectedLabel();
                    break;
                }
            }
            tString wValue;
            tTextEditor* wEditor = RowEditor(wRow);
            if (wEditor != nullptr) {
                wValue = Utf16ToUtf8(wEditor->Text());
            }
            tString wToken = TrackToken(wKind, wValue);
            if (wToken == "") {
                continue;
            }
            if (wOut != "") {
                wOut += " ";
            }
            wOut += wToken;
        }
        return wOut;
    }

    void PlaceChrome() {
        tGridForm& wForm = GridForm();
        if (wForm.m_PlaceMode == nullptr) {
            return;
        }
        tString wMode = wForm.m_PlaceMode->SelectedLabel();
        tBool wStart = wMode != "auto";
        tBool wEnd = (wMode == "line / span") || (wMode == "line / line") || (wMode == "line / end");
        if (wForm.m_PlaceStart != nullptr) {
            wForm.m_PlaceStart->Enabled(wStart);
        }
        if (wForm.m_PlaceEnd != nullptr) {
            wForm.m_PlaceEnd->Enabled(wEnd);
        }
        if (wForm.m_PlaceStartLabel != nullptr) {
            tString wLabel = "Line";
            if (wMode == "span") {
                wLabel = "Span";
            } else if ((wMode == "line / line") || (wMode == "line / end") || (wMode == "line / span")) {
                wLabel = "Start";
            }
            wForm.m_PlaceStartLabel->Text(wLabel);
        }
        if (wForm.m_PlaceEndLabel != nullptr) {
            tString wLabel = "End";
            if (wMode == "line / span") {
                wLabel = "Span";
            } else if (wMode == "line / end") {
                wLabel = "From end";
            }
            wForm.m_PlaceEndLabel->Text(wLabel);
        }
    }

    void ParsePlacement(const tString& sText, tString& sMode, tString& sStart, tString& sEnd) {
        tString wText = GridTrim(sText);
        sMode = "auto";
        sStart = "";
        sEnd = "";
        if (wText == "") {
            return;
        }
        tSize wSlash = wText.find('/');
        if ((wText.compare(0, 5, "span ") == 0) && (wSlash == tString::npos)) {
            sMode = "span";
            sStart = GridTrim(wText.substr(5));
            return;
        }
        if (wSlash == tString::npos) {
            sMode = "line";
            sStart = wText;
            return;
        }
        tString wLeft = GridTrim(wText.substr(0, wSlash));
        tString wRight = GridTrim(wText.substr(wSlash + 1));
        sStart = wLeft;
        if (wRight.compare(0, 5, "span ") == 0) {
            sMode = "line / span";
            sEnd = GridTrim(wRight.substr(5));
            return;
        }
        if ((wRight != "") && (wRight[0] == '-')) {
            sMode = "line / end";
            sEnd = wRight.substr(1);
            return;
        }
        sMode = "line / line";
        sEnd = wRight;
    }

    tString PlacementFromForm() {
        tGridForm& wForm = GridForm();
        if (wForm.m_PlaceMode == nullptr) {
            return tString();
        }
        tString wMode = wForm.m_PlaceMode->SelectedLabel();
        tString wStart;
        tString wEnd;
        if (wForm.m_PlaceStart != nullptr) {
            wStart = GridTrim(Utf16ToUtf8(wForm.m_PlaceStart->Text()));
        }
        if (wForm.m_PlaceEnd != nullptr) {
            wEnd = GridTrim(Utf16ToUtf8(wForm.m_PlaceEnd->Text()));
        }
        if ((wMode == "auto") || ((wMode == "line") && (wStart == ""))) {
            return tString();
        }
        if (wMode == "line") {
            return wStart;
        }
        if (wMode == "span") {
            return (wStart == "") ? tString() : tString("span ") + wStart;
        }
        if (wMode == "line / span") {
            if (wStart == "") {
                return (wEnd == "") ? tString() : tString("span ") + wEnd;
            }
            if (wEnd == "") {
                return wStart;
            }
            return wStart + " / span " + wEnd;
        }
        if (wMode == "line / end") {
            if ((wEnd != "") && (wEnd[0] != '-')) {
                wEnd = tString("-") + wEnd;
            }
            if (wStart == "") {
                return wEnd;
            }
            if (wEnd == "") {
                return wStart;
            }
            return wStart + " / " + wEnd;
        }
        if (wStart == "") {
            return wEnd;
        }
        if (wEnd == "") {
            return wStart;
        }
        return wStart + " / " + wEnd;
    }

    void WriteGridField(const tString& sProperty, const tString& sText) {
        tWindow* wWindow = tWindow::Instance();
        if ((wWindow == nullptr) || (sProperty == "")) {
            return;
        }
        tTextEditor* wField = wWindow->FindWidget<tTextEditor>(PropertyFieldId(sProperty.c_str()));
        if (wField == nullptr) {
            return;
        }
        wField->Text(Utf8ToUtf16(sText));
        CommitProperties(wWindow, true);
    }

    tButton* FormButton(const tString& sId, const tString& sText, tDisplay sDisplay, const tString& sClose) {
        tButton* wButton = dynamic_cast<tButton*>(tWidgetFactory::CreateWidget("button"));
        if (wButton == nullptr) {
            return nullptr;
        }
        wButton->Id(sId);
        wButton->SubClass("button_tool");
        wButton->Display(sDisplay);
        wButton->UnitWidth(tUnitCss(72, tUnitMetrics::pixels));
        wButton->UnitHeight(tUnitCss(28, tUnitMetrics::pixels));
        wButton->Text(sText);
        if (sClose != "") {
            wButton->CloseAction(sClose);
        }
        return wButton;
    }

    void EnsureTrackPopup() {
        tGridForm& wForm = GridForm();
        if (wForm.m_Tracks != nullptr) {
            return;
        }
        tWindow* wWindow = tWindow::Instance();
        tWidget* wRoot = (wWindow == nullptr) ? nullptr : wWindow->Root();
        if (wRoot == nullptr) {
            return;
        }
        tWidgetFactory::RegisterWidgets();
        tPopup* wPopup = new tPopup("P_GridTracks", tDisplay::Absolute, tUnitCss(), tUnitCss(),
                                    tUnitCss(300, tUnitMetrics::pixels), tUnitCss(280, tUnitMetrics::pixels), false);
        wPopup->SubClass("popup");
        wPopup->OutsideAction("cancel");
        wPopup->EscapeAction("cancel");
        wPopup->DefaultId("P_GridTracksOk");
        wPopup->Visible(false);
        tLabel* wTitle = dynamic_cast<tLabel*>(tWidgetFactory::CreateWidget("label"));
        if (wTitle != nullptr) {
            wTitle->Id("P_GridTrackTitle");
            wTitle->SubClass("prop_family");
            wTitle->Display(tDisplay::Top);
            wTitle->UnitWidth(tUnitCss(100, tUnitMetrics::percent));
            wTitle->UnitHeight(tUnitCss(24, tUnitMetrics::pixels));
            wTitle->Text("Columns");
            wPopup->AddChildren(wTitle);
            wForm.m_TrackTitle = wTitle;
        }
        tWidget* wBar = tWidgetFactory::CreateWidget("widget");
        if (wBar != nullptr) {
            wBar->Id("P_GridTrackBar");
            wBar->Display(tDisplay::Bottom);
            wBar->UnitWidth(tUnitCss(100, tUnitMetrics::percent));
            wBar->UnitHeight(tUnitCss(32, tUnitMetrics::pixels));
            tButton* wAdd = FormButton("P_GridTrackAdd", "+", tDisplay::Left, "");
            if (wAdd != nullptr) {
                wAdd->UnitWidth(tUnitCss(32, tUnitMetrics::pixels));
                wAdd->Clicked.Connect([](tButton*) {
                    tWidget* wList = GridForm().m_TrackList;
                    GridForm().m_Filling = true;
                    AddTrackRow(wList, "fr", "1fr");
                    GridForm().m_Filling = false;
                    if (wList != nullptr) {
                        wList->ApplyFormat();
                    }
                });
                wBar->AddChildren(wAdd);
            }
            tButton* wOk = FormButton("P_GridTracksOk", "OK", tDisplay::Right, "ok");
            if (wOk != nullptr) {
                wBar->AddChildren(wOk);
            }
            tButton* wCancel = FormButton("P_GridTracksCancel", "Cancel", tDisplay::Right, "cancel");
            if (wCancel != nullptr) {
                wBar->AddChildren(wCancel);
            }
            wPopup->AddChildren(wBar);
        }
        tWidget* wList = tWidgetFactory::CreateWidget("scrollview");
        if (wList != nullptr) {
            wList->Id("P_GridTrackList");
            wList->SubClass("prop_body");
            wList->Display(tDisplay::Client);
            wPopup->AddChildren(wList);
            wForm.m_TrackList = wList;
        }
        wPopup->Closed.Connect([](tModal*, tString sAction) {
            if (!tModal::IsOk(sAction)) {
                return;
            }
            WriteGridField(GridForm().m_TrackProperty, TracksFromForm());
        });
        wRoot->AddChildren(wPopup);
        wForm.m_Tracks = wPopup;
    }

    void EnsurePlacePopup() {
        tGridForm& wForm = GridForm();
        if (wForm.m_Place != nullptr) {
            return;
        }
        tWindow* wWindow = tWindow::Instance();
        tWidget* wRoot = (wWindow == nullptr) ? nullptr : wWindow->Root();
        if (wRoot == nullptr) {
            return;
        }
        tWidgetFactory::RegisterWidgets();
        tPopup* wPopup = new tPopup("P_GridPlace", tDisplay::Absolute, tUnitCss(), tUnitCss(),
                                    tUnitCss(280, tUnitMetrics::pixels), tUnitCss(168, tUnitMetrics::pixels), false);
        wPopup->SubClass("popup");
        wPopup->OutsideAction("cancel");
        wPopup->EscapeAction("cancel");
        wPopup->DefaultId("P_GridPlaceOk");
        wPopup->Visible(false);
        tLabel* wTitle = dynamic_cast<tLabel*>(tWidgetFactory::CreateWidget("label"));
        if (wTitle != nullptr) {
            wTitle->Id("P_GridPlaceTitle");
            wTitle->SubClass("prop_family");
            wTitle->Display(tDisplay::Top);
            wTitle->UnitWidth(tUnitCss(100, tUnitMetrics::percent));
            wTitle->UnitHeight(tUnitCss(24, tUnitMetrics::pixels));
            wTitle->Text("Column");
            wPopup->AddChildren(wTitle);
            wForm.m_PlaceTitle = wTitle;
        }
        tWidget* wBar = tWidgetFactory::CreateWidget("widget");
        if (wBar != nullptr) {
            wBar->Id("P_GridPlaceBar");
            wBar->Display(tDisplay::Bottom);
            wBar->UnitWidth(tUnitCss(100, tUnitMetrics::percent));
            wBar->UnitHeight(tUnitCss(32, tUnitMetrics::pixels));
            tButton* wOk = FormButton("P_GridPlaceOk", "OK", tDisplay::Right, "ok");
            if (wOk != nullptr) {
                wBar->AddChildren(wOk);
            }
            tButton* wCancel = FormButton("P_GridPlaceCancel", "Cancel", tDisplay::Right, "cancel");
            if (wCancel != nullptr) {
                wBar->AddChildren(wCancel);
            }
            wPopup->AddChildren(wBar);
        }
        tComboBox* wMode = dynamic_cast<tComboBox*>(tWidgetFactory::CreateWidget("combobox"));
        if (wMode != nullptr) {
            wMode->Id("P_GridPlaceMode");
            wMode->SubClass("prop_field");
            wMode->Display(tDisplay::Top);
            wMode->UnitWidth(tUnitCss(100, tUnitMetrics::percent));
            wMode->UnitHeight(tUnitCss(28, tUnitMetrics::pixels));
            wMode->SvgDropDown("chevron_down");
            wMode->MenuClass("menu");
            wMode->AddItem("auto", nullptr);
            wMode->AddItem("line", nullptr);
            wMode->AddItem("span", nullptr);
            wMode->AddItem("line / span", nullptr);
            wMode->AddItem("line / line", nullptr);
            wMode->AddItem("line / end", nullptr);
            wMode->SelectionChanged.Connect([](tComboBox*, tInt, tMenuItem*) {
                if (!GridForm().m_Filling) {
                    PlaceChrome();
                }
            });
            wPopup->AddChildren(wMode);
            wForm.m_PlaceMode = wMode;
        }
        auto wLine = [](const tString& sId, const tString& sLabel, tLabel** sOutLabel, tTextEditor** sOutEditor) {
            tWidget* wRow = tWidgetFactory::CreateWidget("widget");
            if (wRow == nullptr) {
                return wRow;
            }
            wRow->Id(sId + "Row");
            wRow->Display(tDisplay::Top);
            wRow->UnitWidth(tUnitCss(100, tUnitMetrics::percent));
            wRow->UnitHeight(tUnitCss(28, tUnitMetrics::pixels));
            tLabel* wName = dynamic_cast<tLabel*>(tWidgetFactory::CreateWidget("label"));
            if (wName != nullptr) {
                wName->Id(sId + "Label");
                wName->SubClass("prop_label");
                wName->Display(tDisplay::Left);
                wName->UnitWidth(tUnitCss(72, tUnitMetrics::pixels));
                wName->UnitHeight(tUnitCss(100, tUnitMetrics::percent));
                wName->Text(sLabel);
                wRow->AddChildren(wName);
                *sOutLabel = wName;
            }
            tTextEditor* wEditor = dynamic_cast<tTextEditor*>(tWidgetFactory::CreateWidget("editor"));
            if (wEditor != nullptr) {
                wEditor->Id(sId);
                wEditor->SubClass("prop_field");
                wEditor->Display(tDisplay::Client);
                wRow->AddChildren(wEditor);
                *sOutEditor = wEditor;
            }
            return wRow;
        };
        tWidget* wStart = wLine("P_GridPlaceStart", "Line", &wForm.m_PlaceStartLabel, &wForm.m_PlaceStart);
        if (wStart != nullptr) {
            wPopup->AddChildren(wStart);
        }
        tWidget* wEnd = wLine("P_GridPlaceEnd", "End", &wForm.m_PlaceEndLabel, &wForm.m_PlaceEnd);
        if (wEnd != nullptr) {
            wPopup->AddChildren(wEnd);
        }
        wPopup->Closed.Connect([](tModal*, tString sAction) {
            if (!tModal::IsOk(sAction)) {
                return;
            }
            WriteGridField(GridForm().m_PlaceProperty, PlacementFromForm());
        });
        wRoot->AddChildren(wPopup);
        wForm.m_Place = wPopup;
    }

    void OpenGridPopup(tButton* sButton, const tString& sProperty) {
        if ((sButton == nullptr) || (sProperty == "")) {
            return;
        }
        tWindow* wWindow = sButton->Window();
        if (wWindow == nullptr) {
            return;
        }
        tTextEditor* wField = wWindow->FindWidget<tTextEditor>(PropertyFieldId(sProperty.c_str()));
        if ((wField == nullptr) || !wField->IsEnabled()) {
            return;
        }
        tString wText = Utf16ToUtf8(wField->Text());
        if (GridTracksProperty(sProperty)) {
            EnsureTrackPopup();
            tGridForm& wForm = GridForm();
            if ((wForm.m_Tracks == nullptr) || wForm.m_Tracks->IsOpen()) {
                return;
            }
            wForm.m_TrackProperty = sProperty;
            if (wForm.m_TrackTitle != nullptr) {
                wForm.m_TrackTitle->Text((sProperty == "grid-template-rows") ? "Rows" : "Columns");
            }
            wForm.m_Filling = true;
            ClearTrackRows(wForm.m_TrackList);
            tGridTracks wTracks = tWidget::GridTracksFromText(wText.c_str());
            for (const tGridTrack& wTrack : wTracks) {
                tString wKind;
                tString wValue;
                TrackFields(wTrack, wKind, wValue);
                AddTrackRow(wForm.m_TrackList, wKind, wValue);
            }
            wForm.m_Filling = false;
            if (wForm.m_TrackList != nullptr) {
                wForm.m_TrackList->ApplyFormat();
            }
            wForm.m_Tracks->Open(sButton);
            return;
        }
        if (!GridPlaceProperty(sProperty)) {
            return;
        }
        EnsurePlacePopup();
        tGridForm& wForm = GridForm();
        if ((wForm.m_Place == nullptr) || wForm.m_Place->IsOpen()) {
            return;
        }
        wForm.m_PlaceProperty = sProperty;
        if (wForm.m_PlaceTitle != nullptr) {
            wForm.m_PlaceTitle->Text((sProperty == "grid-row") ? "Row" : "Column");
        }
        tString wMode;
        tString wStart;
        tString wEnd;
        ParsePlacement(wText, wMode, wStart, wEnd);
        wForm.m_Filling = true;
        if (wForm.m_PlaceMode != nullptr) {
            tInt wIndex = wForm.m_PlaceMode->IndexOf(wMode);
            wForm.m_PlaceMode->Select(wIndex < 0 ? 0 : wIndex);
        }
        if (wForm.m_PlaceStart != nullptr) {
            wForm.m_PlaceStart->Text(Utf8ToUtf16(wStart));
        }
        if (wForm.m_PlaceEnd != nullptr) {
            wForm.m_PlaceEnd->Text(Utf8ToUtf16(wEnd));
        }
        wForm.m_Filling = false;
        PlaceChrome();
        wForm.m_Place->Open(sButton);
    }

    void BuildPropertyRows(tWindow* sWindow, tWidget* sHost, const tVectorPropertyDesc& sList) {
        tWidget::tVectorWidget wRows;
        for (tInt wIndex = 0; wIndex < sHost->ChildrenCount(); wIndex++) {
            tWidget* wChild = sHost->ChildrenAt(wIndex);
            if (wChild == nullptr) {
                continue;
            }
            tString wClass = wChild->Class();
            if ((wClass == "prop_group") || (wClass == "prop_gap") || (wClass == "prop_row")) {
                wRows.push_back(wChild);
            }
        }
        // The fields are about to be deleted. Drop their saved text first.
        DesignState().m_PropertyOrigin.clear();
        for (tWidget* wRow : wRows) {
            DestroyWidget(wRow);
        }
        tWidgetFactory::RegisterWidgets();
        tString wFamily;
        tWidget* wGroup = nullptr;
        tWidget* wBody = nullptr;
        for (const tPropertyDesc& wDesc : sList) {
            tString wNextFamily = (wDesc.m_Family != nullptr) ? wDesc.m_Family : "";
            if ((wNextFamily != "") && (wNextFamily != wFamily)) {
                wFamily = wNextFamily;
                wGroup = nullptr;
                wBody = nullptr;
                wGroup = tWidgetFactory::CreateWidget("widget");
                if (wGroup != nullptr) {
                    tBool wOpen = FamilyOpen(wFamily);
                    wGroup->Id(tString("PGroup_") + wFamily);
                    wGroup->SubClass("prop_group");
                    wGroup->Display(tDisplay::Top);
                    wGroup->Layout(tLayout::Block);
                    wGroup->UnitWidth(tUnitCss(100, tUnitMetrics::percent));
                    tWidget* wHead = tWidgetFactory::CreateWidget("widget");
                    if (wHead != nullptr) {
                        wHead->Id(tString("PFamily_") + wFamily);
                        wHead->SubClass("prop_head");
                        wHead->Display(tDisplay::Top);
                        wHead->UnitWidth(tUnitCss(100, tUnitMetrics::percent));
                        wHead->UnitHeight(tUnitCss(kFamilyBandHeight, tUnitMetrics::pixels));
                        tButton* wFold = dynamic_cast<tButton*>(tWidgetFactory::CreateWidget("button"));
                        if (wFold != nullptr) {
                            wFold->Id(tString("PFold_") + wFamily);
                            wFold->SubClass("prop_fold");
                            wFold->Display(tDisplay::Left);
                            wFold->UnitWidth(tUnitCss(kFamilyBandHeight, tUnitMetrics::pixels));
                            wFold->UnitHeight(tUnitCss(100, tUnitMetrics::percent));
                            wFold->Text(wOpen ? tString("-") : tString("+"));
                            wFold->Clicked.Connect([](tButton* sButton) {
                                if ((sButton == nullptr) || (sButton->Parent() == nullptr)) {
                                    return;
                                }
                                tWidget* wBox = sButton->Parent()->Parent();
                                if (wBox == nullptr) {
                                    return;
                                }
                                tString wName = wBox->Id();
                                const tString wPrefix = "PGroup_";
                                if (wName.compare(0, wPrefix.size(), wPrefix) == 0) {
                                    wName = wName.substr(wPrefix.size());
                                }
                                tBool wNext = !FamilyOpen(wName);
                                FamilyOpen(wName, wNext);
                                ApplyFamilyOpen(wBox, wNext);
                            });
                            wHead->AddChildren(wFold);
                        }
                        tLabel* wTitle = dynamic_cast<tLabel*>(tWidgetFactory::CreateWidget("label"));
                        if (wTitle != nullptr) {
                            wTitle->Id(tString("PFamilyLabel_") + wFamily);
                            wTitle->SubClass("prop_family");
                            wTitle->Display(tDisplay::Client);
                            wTitle->Text(wFamily);
                            wHead->AddChildren(wTitle);
                        }
                        wGroup->AddChildren(wHead);
                    }
                    wBody = tWidgetFactory::CreateWidget("widget");
                    if (wBody != nullptr) {
                        wBody->Id(tString("PBody_") + wFamily);
                        wBody->SubClass("prop_body");
                        wBody->Display(tDisplay::Top);
                        wBody->Layout(tLayout::Block);
                        wBody->UnitWidth(tUnitCss(100, tUnitMetrics::percent));
                        wBody->Visible(wOpen);
                        wGroup->AddChildren(wBody);
                    }
                    sHost->AddChildren(wGroup);
                    tWidget* wGap = tWidgetFactory::CreateWidget("widget");
                    if (wGap != nullptr) {
                        wGap->Id(tString("PGap_") + wFamily);
                        wGap->SubClass("prop_gap");
                        wGap->Display(tDisplay::Top);
                        wGap->UnitWidth(tUnitCss(100, tUnitMetrics::percent));
                        wGap->UnitHeight(tUnitCss(kFamilyGap, tUnitMetrics::pixels));
                        sHost->AddChildren(wGap);
                    }
                }
            }
            tWidget* wRow = tWidgetFactory::CreateWidget("widget");
            if (wRow == nullptr) {
                continue;
            }
            wRow->Id(tString("PRow_") + wDesc.m_Name);
            wRow->SubClass("prop_row");
            wRow->Display(tDisplay::Top);
            wRow->UnitWidth(tUnitCss(100, tUnitMetrics::percent));
            wRow->UnitHeight(tUnitCss(kPropertyRowHeight, tUnitMetrics::pixels));
            tLabel* wLabel = dynamic_cast<tLabel*>(tWidgetFactory::CreateWidget("label"));
            if (wLabel != nullptr) {
                wLabel->Id(tString("PLabel_") + wDesc.m_Name);
                wLabel->SubClass("prop_label");
                wLabel->Display(tDisplay::Left);
                wLabel->UnitWidth(tUnitCss(140, tUnitMetrics::pixels));
                wLabel->UnitHeight(tUnitCss(100, tUnitMetrics::percent));
                wLabel->Text(wDesc.m_Name);
                wRow->AddChildren(wLabel);
            }
            tBool wList = (wDesc.m_Kind == tPropertyKind::Enum) || (wDesc.m_Kind == tPropertyKind::Bool);
            tString wFieldId = PropertyFieldId(wDesc.m_Name);
            if (wList) {
                tComboBox* wCombo = dynamic_cast<tComboBox*>(tWidgetFactory::CreateWidget("combobox"));
                if (wCombo != nullptr) {
                    wCombo->Id(wFieldId);
                    wCombo->SubClass("prop_field");
                    wCombo->Display(tDisplay::Client);
                    wCombo->SvgDropDown("chevron_down");
                    wCombo->MenuClass("menu");
                    AddChoices(wCombo, wDesc.m_Choices);
                    wCombo->SelectionChanged.Connect([sWindow](tComboBox*, tInt, tMenuItem*) {
                        // Select() while the rows are filled must not write or touch the old fields.
                        if (DesignState().m_FillingProperties) {
                            return;
                        }
                        // A list choice is a commit and an undo step. An open text edit is not.
                        RestorePropertyFields();
                        CommitProperties(sWindow, true);
                    });
                    // Up and Down move to the previous or next property. The list still changes with the mouse.
                    wCombo->Key.Connect([](tWidget* sWidget, skui::Key sKey, skui::InputState sState, skui::ModifierKey, tBool* sHandled) {
                        if (sState != skui::InputState::kDown) {
                            return;
                        }
                        if ((sKey != skui::Key::kUp) && (sKey != skui::Key::kDown)) {
                            return;
                        }
                        FocusPropertyStep(sWidget, (sKey == skui::Key::kDown) ? 1 : -1);
                        if (sHandled != nullptr) {
                            *sHandled = true;
                        }
                    });
                    wRow->AddChildren(wCombo);
                }
            } else {
                tTextEditor* wEditor = dynamic_cast<tTextEditor*>(tWidgetFactory::CreateWidget("editor"));
                if (wEditor != nullptr) {
                    wEditor->Id(wFieldId);
                    wEditor->SubClass("prop_field");
                    wEditor->Display(tDisplay::Client);
                    // Leaving the field restores it. Return is the only key that writes.
                    wEditor->EditingFinished.Connect([](tTextEditor* sEditor) {
                        RestorePropertyField(sEditor);
                    });
                    // Up and Down walk the property list. Escape and leaving restore the value.
                    wEditor->Key.Connect([](tWidget* sWidget, skui::Key sKey, skui::InputState sState, skui::ModifierKey, tBool* sHandled) {
                        if (sState != skui::InputState::kDown) {
                            return;
                        }
                        tTextEditor* wField = dynamic_cast<tTextEditor*>(sWidget);
                        if (wField == nullptr) {
                            return;
                        }
                        if (sKey == skui::Key::kOK) {
                            CommitProperties(wField->Window(), true);
                            if (sHandled != nullptr) {
                                *sHandled = true;
                            }
                            return;
                        }
                        if (sKey == skui::Key::kEscape) {
                            RestorePropertyField(wField);
                            if (sHandled != nullptr) {
                                *sHandled = true;
                            }
                            return;
                        }
                        if ((sKey == skui::Key::kUp) || (sKey == skui::Key::kDown)) {
                            FocusPropertyStep(wField, (sKey == skui::Key::kDown) ? 1 : -1);
                            if (sHandled != nullptr) {
                                *sHandled = true;
                            }
                        }
                    });
                    wEditor->Char.Connect([](tWidget*, SkUnichar sChar, skui::ModifierKey, tBool* sHandled) {
                        // Escape is also delivered as a character. It must not be inserted.
                        if (sChar == 0x1B && (sHandled != nullptr)) {
                            *sHandled = true;
                        }
                    });
                    // Columns, rows, and the cell: a form writes the same text.
                    if (GridTracksProperty(wDesc.m_Name) || GridPlaceProperty(wDesc.m_Name)) {
                        tButton* wAssist = dynamic_cast<tButton*>(tWidgetFactory::CreateWidget("button"));
                        if (wAssist != nullptr) {
                            wAssist->Id(tString("PGrid_") + wDesc.m_Name);
                            wAssist->SubClass("prop_grid");
                            wAssist->Display(tDisplay::Right);
                            wAssist->UnitWidth(tUnitCss(22, tUnitMetrics::pixels));
                            wAssist->UnitHeight(tUnitCss(100, tUnitMetrics::percent));
                            wAssist->Text("...");
                            tString wProperty = wDesc.m_Name;
                            wAssist->Clicked.Connect([wProperty](tButton* sButton) {
                                OpenGridPopup(sButton, wProperty);
                            });
                            wRow->AddChildren(wAssist);
                        }
                    }
                    wRow->AddChildren(wEditor);
                }
            }
            if (wBody != nullptr) {
                wBody->AddChildren(wRow);
                SizeFamily(wGroup, FamilyOpen(wFamily));
            } else {
                sHost->AddChildren(wRow);
            }
        }
        sHost->ApplyFormat();
    }

    void FillProperties(tWindow* sWindow, tWidget* sWidget, const tVectorPropertyDesc& sList) {
        DesignState().m_FillingProperties = true;
        tBool wOn = (sWidget != nullptr);
        for (const tPropertyDesc& wDesc : sList) {
            tString wValue;
            if (wOn) {
                sWidget->PropertyText(wDesc.m_Name, wValue);
            }
            tBool wList = (wDesc.m_Kind == tPropertyKind::Enum) || (wDesc.m_Kind == tPropertyKind::Bool);
            if (wList) {
                tComboBox* wCombo = sWindow->FindWidget<tComboBox>(PropertyFieldId(wDesc.m_Name));
                if (wCombo != nullptr) {
                    wCombo->Enabled(wOn);
                    wCombo->Select(wOn ? wCombo->IndexOf(wValue) : -1);
                }
            } else {
                tTextEditor* wEditor = sWindow->FindWidget<tTextEditor>(PropertyFieldId(wDesc.m_Name));
                if (wEditor != nullptr) {
                    wEditor->Enabled(wOn);
                    wEditor->Text(Utf8ToUtf16(wValue));
                }
            }
        }
        DesignState().m_FillingProperties = false;
        RememberPropertyOrigin(sWindow, sWidget);
    }

    // Derived classes append Content after the base list. Show it under Identity.
    void PlaceContentAfterIdentity(tVectorPropertyDesc& sList) {
        tVectorPropertyDesc wIdentity;
        tVectorPropertyDesc wContent;
        tVectorPropertyDesc wRest;
        for (const tPropertyDesc& wDesc : sList) {
            tString wFamily = (wDesc.m_Family != nullptr) ? wDesc.m_Family : "";
            if (wFamily == "Identity") {
                wIdentity.push_back(wDesc);
            } else if (wFamily == "Content") {
                wContent.push_back(wDesc);
            } else {
                wRest.push_back(wDesc);
            }
        }
        sList.clear();
        sList.insert(sList.end(), wIdentity.begin(), wIdentity.end());
        sList.insert(sList.end(), wContent.begin(), wContent.end());
        sList.insert(sList.end(), wRest.begin(), wRest.end());
    }

} // namespace

    void RefreshProperties(tWindow* sWindow, tWidget* sWidget) {
        if (sWindow == nullptr) {
            return;
        }
        tWidget* wHost = sWindow->FindWidget<tWidget>("Properties");
        if (wHost == nullptr) {
            return;
        }
        tVectorPropertyDesc wList;
        if (sWidget != nullptr) {
            sWidget->Properties(wList);
        } else {
            tWidget wBase;
            wBase.Properties(wList);
        }
        PlaceContentAfterIdentity(wList);
        tString wSignature;
        for (const tPropertyDesc& wDesc : wList) {
            wSignature += wDesc.m_Name;
            wSignature += "@";
            if (wDesc.m_Family != nullptr) {
                wSignature += wDesc.m_Family;
            }
            wSignature += ";";
        }
        if (wSignature != DesignState().m_PropertySignature) {
            DesignState().m_PropertySignature = wSignature;
            DesignState().m_FillingProperties = true;
            BuildPropertyRows(sWindow, wHost, wList);
            DesignState().m_FillingProperties = false;
        }
        FillProperties(sWindow, sWidget, wList);
    }

namespace {

    // Writes the edited fields onto the selected widget.
    // sRecordUndo keeps each written property as an undo step: a text field written
    // with Enter, or a list choice.
    void ApplyProperties(tWindow* sWindow, tWidget* sWidget, tBool sRecordUndo) {
        if (DesignState().m_FillingProperties || (sWindow == nullptr) || (sWidget == nullptr)) {
            return;
        }
        tVectorPropertyDesc wList;
        sWidget->Properties(wList);
        tBool wLayout = false;
        tBool wChanged = false;
        for (const tPropertyDesc& wDesc : wList) {
            tString wNext;
            tBool wListField = (wDesc.m_Kind == tPropertyKind::Enum) || (wDesc.m_Kind == tPropertyKind::Bool);
            if (wListField) {
                tComboBox* wCombo = sWindow->FindWidget<tComboBox>(PropertyFieldId(wDesc.m_Name));
                if (wCombo == nullptr) {
                    continue;
                }
                wNext = wCombo->SelectedLabel();
            } else {
                tTextEditor* wEditor = sWindow->FindWidget<tTextEditor>(PropertyFieldId(wDesc.m_Name));
                if (wEditor == nullptr) {
                    continue;
                }
                wNext = Utf16ToUtf8(wEditor->Text());
            }
            tString wOld;
            sWidget->PropertyText(wDesc.m_Name, wOld);
            if (wNext == wOld) {
                continue;
            }
            if ((tString(wDesc.m_Name) == "id") && (wNext == "")) {
                continue;
            }
            if (!sWidget->SetPropertyText(wDesc.m_Name, wNext)) {
                continue;
            }
            if (sRecordUndo) {
                DesignCommitProperty(sWidget, wDesc.m_Name, wOld, wNext);
            }
            wChanged = true;
            if (PropertyRelayout(wDesc)) {
                wLayout = true;
            }
        }
        if (wLayout && (sWidget->Parent() != nullptr)) {
            sWidget->Parent()->ApplyFormatUp();
        }
        // Layout and paint of the page, the selection and the shell.
        if (wChanged) {
            sWindow->Invalidate();
        }
        RememberPropertyOrigin(sWindow, sWidget);
    }

} // namespace

    void CommitProperties(tWindow* sWindow, tBool sRecordUndo) {
        if (DesignState().m_MovingProperty) {
            return;
        }
        tDesignPick* wPick = (sWindow == nullptr) ? nullptr : sWindow->FindWidget<tDesignPick>("DesignPick");
        if (wPick != nullptr) {
            ApplyProperties(sWindow, wPick->Selected(), sRecordUndo);
        }
    }

    void ConnectProperties(tWindow* sWindow) {
        RefreshProperties(sWindow, nullptr);
    }

}
