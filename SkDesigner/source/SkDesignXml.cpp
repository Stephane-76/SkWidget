//=============================================================================
// SkDesignXml.cpp
//=============================================================================
#include "../include/SkDesignXml.hpp"
#include "../include/SkDesignCssProps.hpp"
#include "../include/SkDesignDrop.hpp"
#include "../include/SkDesignMain.hpp"
#include "../include/SkDesignPages.hpp"
#include "../include/SkDesignPick.hpp"
#include "../include/SkDesignState.hpp"
#include "../include/SkDesignStyle.hpp"
#include "../include/SkDesignUndo.hpp"

#include <SkApplication.hpp>
#include <SkBorder.hpp>
#include <SkButton.hpp>
#include <SkCalendar.hpp>
#include <SkCheck.hpp>
#include <SkClock.hpp>
#include <SkColorPicker.hpp>
#include <SkComboBox.hpp>
#include <SkFontBox.hpp>
#include <SkGroup.hpp>
#include <SkLabel.hpp>
#include <SkListBox.hpp>
#include <SkMenu.hpp>
#include <SkModal.hpp>
#include <SkPopup.hpp>
#include <SkRadio.hpp>
#include <SkScrollView.hpp>
#include <SkSlider.hpp>
#include <SkSplitter.hpp>
#include <SkSwitch.hpp>
#include <SkTab.hpp>
#include <SkTextEditor.hpp>
#include <SkToggleButton.hpp>
#include <SkTreeView.hpp>
#include <SkUtf.hpp>
#include <SkWidgetFactory.hpp>
#include <SkXmlNode.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

using namespace SkRoot;
using namespace SkFormat;

namespace SkUI {

namespace {

    // The class the designer gives to every widget of the page. It is chrome,
    // so it is not written, and a loaded widget without a class gets it back.
    const tChar* const kPlacedClass = "placed";

    typedef std::vector<tXmlNode*> tVectorXmlNode;

    tString EscapeAttribute(const tString& sText) {
        tString wOut;
        for (tChar wChar : sText) {
            switch (wChar) {
            case '&': wOut += "&amp;"; break;
            case '<': wOut += "&lt;"; break;
            case '>': wOut += "&gt;"; break;
            case '"': wOut += "&quot;"; break;
            case '\n': wOut += "&#10;"; break;
            case '\r': wOut += "&#13;"; break;
            case '\t': wOut += "&#9;"; break;
            default: wOut += wChar; break;
            }
        }
        return wOut;
    }

    // Element text: only the markup characters need an entity, line ends stay as they are.
    tString EscapeText(const tString& sText) {
        tString wOut;
        for (tChar wChar : sText) {
            switch (wChar) {
            case '&': wOut += "&amp;"; break;
            case '<': wOut += "&lt;"; break;
            case '>': wOut += "&gt;"; break;
            default: wOut += wChar; break;
            }
        }
        return wOut;
    }

    // Only the widgets the designer placed belong to the document. A scroll view
    // also holds its bars, a tab control its tab bar: those are not written.
    tBool IsPlaced(tWidget* sWidget) {
        return (sWidget != nullptr) && sWidget->DragSource();
    }

    // One <item>, including the submenu rows it owns.
    void WriteOwnedItem(tMenuItem* sItem, tInt sDepth, tString& sOut) {
        if (sItem == nullptr) {
            return;
        }
        tString wIndent(static_cast<tSize>(sDepth) * 4, ' ');
        sOut += wIndent + "<item text=\"" + EscapeAttribute(sItem->Label()) + "\"";
        if (sItem->Svg() != "") {
            sOut += " svg=\"" + EscapeAttribute(sItem->Svg()) + "\"";
        }
        if (sItem->Count() == 0) {
            sOut += "/>\n";
            return;
        }
        sOut += ">\n";
        for (tSize wIndex = 0; wIndex < sItem->Count(); wIndex++) {
            WriteOwnedItem(sItem->MenuItem(static_cast<tInt>(wIndex)), sDepth + 1, sOut);
        }
        sOut += wIndent + "</item>\n";
    }

    void WriteTreeItem(tTreeViewItem* sItem, tInt sDepth, tString& sOut) {
        if (sItem == nullptr) {
            return;
        }
        tString wIndent(static_cast<tSize>(sDepth) * 4, ' ');
        sOut += wIndent + "<item text=\"" + EscapeAttribute(sItem->Label()) + "\"";
        if (sItem->Svg() != "") {
            sOut += " svg=\"" + EscapeAttribute(sItem->Svg()) + "\"";
        }
        tBool wChildren = sItem->ChildCount() > 0;
        if (wChildren && !sItem->Expanded()) {
            sOut += " expanded=\"false\"";
        }
        if (!wChildren) {
            sOut += "/>\n";
            return;
        }
        sOut += ">\n";
        for (tInt wIndex = 0; wIndex < sItem->ChildCount(); wIndex++) {
            WriteTreeItem(sItem->ChildAt(wIndex), sDepth + 1, sOut);
        }
        sOut += wIndent + "</item>\n";
    }

    // The popup menu stored on a button. It is not a child widget.
    void WriteButtonMenu(tButton* sButton, tInt sDepth, tString& sOut) {
        if ((sButton == nullptr) || !sButton->HasMenu()) {
            return;
        }
        tString wIndent(static_cast<tSize>(sDepth) * 4, ' ');
        sOut += wIndent + "<menu";
        if (sButton->MenuId() != "") {
            sOut += " id=\"" + EscapeAttribute(sButton->MenuId()) + "\"";
        }
        tString wClass;
        if (sButton->PropertyText("menu-class", wClass) && (wClass != "")) {
            sOut += " class=\"" + EscapeAttribute(wClass) + "\"";
        }
        tString wWidth;
        if (sButton->PropertyText("menu-w", wWidth) && (wWidth != "") && (wWidth != "0")
            && (wWidth != "0px") && (wWidth != "none") && (wWidth != "auto")) {
            sOut += " width=\"" + EscapeAttribute(wWidth) + "\"";
        }
        if (sButton->MenuSvgSubMenu() != "") {
            sOut += " submenu-svg=\"" + EscapeAttribute(sButton->MenuSvgSubMenu()) + "\"";
        }
        sOut += ">\n";
        tMenuItem* wRoot = sButton->MenuItems();
        if (wRoot != nullptr) {
            for (tSize wIndex = 0; wIndex < wRoot->Count(); wIndex++) {
                WriteOwnedItem(wRoot->MenuItem(static_cast<tInt>(wIndex)), sDepth + 1, sOut);
            }
        }
        sOut += wIndent + "</menu>\n";
    }

    // Rows that are not widgets: list, tree, menu, combo, and a button's popup menu.
    // A font combo fills its rows from the system, so those rows stay out of the file.
    void WriteEntries(tWidget* sWidget, tInt sDepth, tString& sOut) {
        tListBox* wList = dynamic_cast<tListBox*>(sWidget);
        if (wList != nullptr) {
            tString wIndent(static_cast<tSize>(sDepth) * 4, ' ');
            for (tInt wIndex = 0; wIndex < wList->ItemCount(); wIndex++) {
                tListBoxItem* wItem = wList->ListBoxItem(wIndex);
                if (wItem == nullptr) {
                    continue;
                }
                sOut += wIndent + "<item text=\"" + EscapeAttribute(wItem->Label()) + "\"";
                if (wItem->Svg() != "") {
                    sOut += " svg=\"" + EscapeAttribute(wItem->Svg()) + "\"";
                }
                sOut += "/>\n";
            }
            return;
        }
        tTreeView* wTree = dynamic_cast<tTreeView*>(sWidget);
        if (wTree != nullptr) {
            for (tInt wIndex = 0; wIndex < wTree->RootCount(); wIndex++) {
                WriteTreeItem(wTree->RootAt(wIndex), sDepth, sOut);
            }
            return;
        }
        tMenu* wMenu = dynamic_cast<tMenu*>(sWidget);
        if (wMenu != nullptr) {
            for (tSize wIndex = 0; wIndex < wMenu->Count(); wIndex++) {
                WriteOwnedItem(wMenu->MenuItem(static_cast<tInt>(wIndex)), sDepth, sOut);
            }
            return;
        }
        if (dynamic_cast<tFontComboBox*>(sWidget) != nullptr) {
            return;
        }
        tComboBox* wCombo = dynamic_cast<tComboBox*>(sWidget);
        if (wCombo != nullptr) {
            for (tSize wIndex = 0; wIndex < wCombo->Count(); wIndex++) {
                WriteOwnedItem(wCombo->Item(static_cast<tInt>(wIndex)), sDepth, sOut);
            }
            return;
        }
        WriteButtonMenu(dynamic_cast<tButton*>(sWidget), sDepth, sOut);
    }

    void WriteWidget(tWidget* sWidget, tInt sDepth, tString& sOut) {
        tString wTag = DesignTagOf(sWidget);
        tString wIndent(static_cast<tSize>(sDepth) * 4, ' ');
        sOut += wIndent + "<" + wTag;
        tWidget* wDefault = tWidgetFactory::CreateWidget(wTag);
        tVectorPropertyDesc wList;
        sWidget->Properties(wList);
        for (const tPropertyDesc& wDesc : wList) {
            tString wName = (wDesc.m_Name != nullptr) ? wDesc.m_Name : "";
            // class is written below. PropertyText gives the tag when there is no class.
            if ((wName == "") || (wName == "class")) {
                continue;
            }
            // A tab control hides the other pages. A modal starts hidden and opens on demand.
            // Neither flag belongs in the file.
            if ((wName == "visible") && ((dynamic_cast<tTab*>(sWidget) != nullptr)
                || (dynamic_cast<tModal*>(sWidget) != nullptr))) {
                continue;
            }
            tString wValue;
            if (!sWidget->PropertyText(wDesc.m_Name, wValue)) {
                continue;
            }
            tString wInitial;
            if ((wDefault != nullptr) && wDefault->PropertyText(wDesc.m_Name, wInitial) && (wInitial == wValue)) {
                continue;
            }
            sOut += " " + wName + "=\"" + EscapeAttribute(wValue) + "\"";
        }
        tColorPicker* wPicker = dynamic_cast<tColorPicker*>(sWidget);
        if (wPicker != nullptr) {
            tColorPicker* wPlain = dynamic_cast<tColorPicker*>(wDefault);
            SkColor wColor = wPicker->Color();
            if ((wPlain == nullptr) || (wPlain->Color() != wColor)) {
                char wHex[8];
                std::snprintf(wHex, sizeof(wHex), "%02X%02X%02X",
                    SkColorGetR(wColor), SkColorGetG(wColor), SkColorGetB(wColor));
                sOut += tString(" color=\"#") + wHex + "\"";
            }
        }
        tMenu* wInline = dynamic_cast<tMenu*>(sWidget);
        if ((wInline != nullptr) && (wInline->SvgSubMenu() != "")) {
            sOut += " submenu-svg=\"" + EscapeAttribute(wInline->SvgSubMenu()) + "\"";
        }
        delete wDefault;
        tString wClass = sWidget->SubClass();
        if ((wClass != "") && (wClass != kPlacedClass)) {
            sOut += tString(" class=\"") + EscapeAttribute(wClass) + "\"";
        }
        // Children in the order of the screen, not of the child vector.
        tWidget::tVectorWidget wChildren;
        sWidget->RenumOrder(wChildren);
        tWidget::tVectorWidget wPlaced;
        for (tWidget* wChild : wChildren) {
            if (IsPlaced(wChild)) {
                wPlaced.push_back(wChild);
            }
        }
        tString wEntries;
        WriteEntries(sWidget, sDepth + 1, wEntries);
        if (wPlaced.empty() && wEntries.empty()) {
            sOut += "/>\n";
            return;
        }
        sOut += ">\n";
        for (tWidget* wChild : wPlaced) {
            WriteWidget(wChild, sDepth + 1, sOut);
        }
        sOut += wEntries;
        sOut += wIndent + "</" + wTag + ">\n";
    }

    // Arms the widgets built from sNode, the way a drop arms a new one. The
    // children are matched by id: the widget also holds children the XML does not name.
    void ArmFromNode(tWidget* sWidget, tXmlNode* sNode) {
        if ((sWidget == nullptr) || (sNode == nullptr)) {
            return;
        }
        ArmPlacedWidget(sWidget, sNode->Name());
        for (tXmlNode* wChildNode = sNode->FirstChild(); wChildNode != nullptr; wChildNode = wChildNode->Next()) {
            tString wId = wChildNode->AttributeString("id");
            for (tInt wIndex = 0; wIndex < sWidget->ChildrenCount(); wIndex++) {
                tWidget* wChild = sWidget->ChildrenAt(wIndex);
                if ((wChild != nullptr) && (wChild->Id() == wId)) {
                    ArmFromNode(wChild, wChildNode);
                    break;
                }
            }
        }
    }

    // Writes the placed children of sRoot, in the order of the screen.
    void WritePlaced(tWidget* sRoot, tInt sDepth, tString& sOut) {
        if (sRoot == nullptr) {
            return;
        }
        tWidget::tVectorWidget wChildren;
        sRoot->RenumOrder(wChildren);
        for (tWidget* wChild : wChildren) {
            if (IsPlaced(wChild)) {
                WriteWidget(wChild, sDepth, sOut);
            }
        }
    }

    // One page read from the file, built before the document is touched.
    struct tLoadedPage {
        tString m_Id;
        tString m_Css;
        tWidget::tVectorWidget m_Widgets;
        tVectorXmlNode m_Nodes;
        // Children that are widgets in the file, even when the factory did not know the tag.
        tInt m_Count = 0;
    };

    // Reads the widgets that are children of sNode. <style> and <screen> are not widgets.
    void ReadPlaced(tXmlNode* sNode, tLoadedPage& sPage) {
        for (tXmlNode* wNode = sNode->FirstChild(); wNode != nullptr; wNode = wNode->Next()) {
            if ((wNode->Name() == "style") || (wNode->Name() == "screen")) {
                continue;
            }
            sPage.m_Count++;
            tWidget* wWidget = tWidgetFactory::ReadWidget(wNode);
            if (wWidget != nullptr) {
                sPage.m_Widgets.push_back(wWidget);
                sPage.m_Nodes.push_back(wNode);
            }
        }
    }

    // Adds the widgets of a loaded page to the widget that holds that page.
    void PlacePage(tWidget* sRoot, tLoadedPage& sPage) {
        for (tSize wIndex = 0; wIndex < sPage.m_Widgets.size(); wIndex++) {
            if ((sRoot != nullptr) && sRoot->AddChildren(sPage.m_Widgets[wIndex])) {
                ArmFromNode(sPage.m_Widgets[wIndex], sPage.m_Nodes[wIndex]);
            } else {
                // Two widgets with the same id at the top of the page.
                delete sPage.m_Widgets[wIndex];
            }
        }
        sPage.m_Widgets.clear();
    }

    // Widgets that sit beside <screen> (the menu bar, the nav bar, the status).
    // They are not a page. The file keeps them, and Save writes them back.
    std::vector<tWidget*>& ShellWidgets() {
        static std::vector<tWidget*> sWidgets;
        return sWidgets;
    }

    void ClearShell() {
        for (tWidget* wWidget : ShellWidgets()) {
            delete wWidget;
        }
        ShellWidgets().clear();
    }

    void TakeShell(tLoadedPage& sPage) {
        ClearShell();
        for (tSize wIndex = 0; wIndex < sPage.m_Widgets.size(); wIndex++) {
            ArmFromNode(sPage.m_Widgets[wIndex], sPage.m_Nodes[wIndex]);
            ShellWidgets().push_back(sPage.m_Widgets[wIndex]);
        }
        sPage.m_Widgets.clear();
    }

    void WriteShell(tString& sOut) {
        for (tWidget* wWidget : ShellWidgets()) {
            WriteWidget(wWidget, 1, sOut);
        }
    }

} // namespace

    tString DesignTagOf(tWidget* sWidget) {
        // The tag is the type name. Class() is the CSS class, which a file may change.
        if (sWidget == nullptr) {
            return "widget";
        }
        tString wTag = sWidget->InternalClass();
        if (wTag == "") {
            return "widget";
        }
        return wTag;
    }

    tString DesignToXml(tWindow* sWindow) {
        tWidget* wPage = (sWindow == nullptr) ? nullptr : sWindow->FindWidget<tWidget>("Design");
        if (wPage == nullptr) {
            return tString();
        }
        tWidgetFactory::RegisterWidgets();
        // An in-place edit is still open: write the typed text, not the empty label.
        tDesignPick* wPick = sWindow->FindWidget<tDesignPick>("DesignPick");
        if (wPick != nullptr) {
            wPick->EndTextEdit(true);
        }
        // The Page editor is the text of the shown page. Take it before the file is written.
        CapturePageDraft(sWindow);
        tString wOut = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<Window version=\"1.0\">\n";
        // The CSS of the design, first so a reader has the styles before the widgets.
        if (HasDesignCss(sWindow)) {
            wOut += "    <style>" + EscapeText(DesignCssText(sWindow)) + "</style>\n";
        }
        // One page that was never named has no <screen>: the file is the page itself.
        // The file keeps the Page editor text, including a text that has not been applied yet.
        tString wFirstStyle = DesignPageText(0);
        if (wFirstStyle.empty()) {
            wFirstStyle = DesignPageCss(0);
        }
        tBool wScreens = (DesignPageCount() > 1) || (DesignPageId(0) != DesignDefaultPageId()) || !wFirstStyle.empty();
        if (!wScreens) {
            WritePlaced(wPage, 1, wOut);
        } else {
            // The frame (menu, navigation, status) is not a screen. It stays above them.
            WriteShell(wOut);
            for (tInt wIndex = 0; wIndex < DesignPageCount(); wIndex++) {
                wOut += "    <screen id=\"" + EscapeAttribute(DesignPageId(wIndex)) + "\">\n";
                tString wStyle = DesignPageText(wIndex);
                if (wStyle.empty()) {
                    wStyle = DesignPageCss(wIndex);
                }
                if (!wStyle.empty()) {
                    wOut += "        <style>" + EscapeText(wStyle) + "</style>\n";
                }
                WritePlaced(DesignPageRoot(sWindow, wIndex), 2, wOut);
                wOut += "    </screen>\n";
            }
        }
        wOut += "</Window>\n";
        return wOut;
    }
    tBool DesignFromXml(tWindow* sWindow, const tString& sXml, tString* sWarning) {
        tWidget* wPage = (sWindow == nullptr) ? nullptr : sWindow->FindWidget<tWidget>("Design");
        if (wPage == nullptr) {
            return false;
        }
        tWidgetFactory::RegisterWidgets();
        tXmlDocument wDocument;
        if (!wDocument.Parse(sXml)) {
            return false;
        }
        tXmlNode* wWindow = wDocument.Root("Window");
        if (wWindow == nullptr) {
            tApplication::ConsoleError("SkDesigner: <Window> is missing\n");
            return false;
        }
        // Build everything before touching the document, so a bad file changes nothing.
        // A file with <screen> elements has one page for each. Without any, the widgets of
        // <Window> are the one page.
        std::vector<tLoadedPage> wLoaded;
        tString wCss;
        tLoadedPage wFlat;
        wFlat.m_Id = DesignDefaultPageId();
        for (tXmlNode* wNode = wWindow->FirstChild(); wNode != nullptr; wNode = wNode->Next()) {
            // The CSS of the design is not a widget.
            if (wNode->Name() == "style") {
                // A document may carry several blocks: the shared sheet, then a screen's.
                // Keeping only the last one drops :root, and var() in the rest cannot resolve.
                if (!wCss.empty() && (wCss.back() != '\n')) {
                    wCss += '\n';
                }
                wCss += wNode->Text();
                continue;
            }
            if (wNode->Name() != "screen") {
                continue;
            }
            tLoadedPage wPageData;
            wPageData.m_Id = wNode->AttributeString("id");
            bool wTaken = wPageData.m_Id.empty();
            for (const tLoadedPage& wOther : wLoaded) {
                wTaken = wTaken || (wOther.m_Id == wPageData.m_Id);
            }
            if (wTaken) {
                tApplication::ConsoleError("SkDesigner: a <screen> without id, or with an id used twice, is skipped\n");
                continue;
            }
            for (tXmlNode* wItem = wNode->FirstChild(); wItem != nullptr; wItem = wItem->Next()) {
                if (wItem->Name() == "style") {
                    wPageData.m_Css += wItem->Text();
                }
            }
            ReadPlaced(wNode, wPageData);
            wLoaded.push_back(wPageData);
        }
        // The widgets of <Window> itself. Next to <screen> elements they are the frame,
        // not a page: Save writes them back above the screens.
        ReadPlaced(wWindow, wFlat);
        tBool wFrame = false;
        if (wLoaded.empty()) {
            wLoaded.push_back(wFlat);
        } else {
            wFrame = wFlat.m_Count > 0;
        }
        tInt wRequested = 0;
        tSize wBuilt = 0;
        for (const tLoadedPage& wPageData : wLoaded) {
            wRequested += wPageData.m_Count;
            wBuilt += wPageData.m_Widgets.size();
        }
        if ((wRequested > 0) && (wBuilt == 0)) {
            if (wFrame) {
                for (tWidget* wWidget : wFlat.m_Widgets) {
                    delete wWidget;
                }
            }
            return false;
        }
        // The old records point at the widgets that are about to go.
        DesignPagesClear(sWindow);
        if (wFrame) {
            TakeShell(wFlat);
        } else {
            ClearShell();
        }
        for (tLoadedPage& wPageData : wLoaded) {
            PlacePage(DesignPageAppend(sWindow, wPageData.m_Id, wPageData.m_Css), wPageData);
        }
        // A file without <style> clears the panel: the styles of the previous design must not stay.
        tString wCssError;
        if (!SetDesignCss(sWindow, wCss, wCssError) && (sWarning != nullptr)) {
            *sWarning = wCssError;
        }
        DesignPagesFinish(sWindow);
        return true;
    }

    tBool DesignNew(tWindow* sWindow) {
        tWidget* wPage = (sWindow == nullptr) ? nullptr : sWindow->FindWidget<tWidget>("Design");
        if (wPage == nullptr) {
            return false;
        }
        // The old records point at the widgets that are about to go.
        ClearShell();
        DesignPagesClear(sWindow);
        DesignPageAppend(sWindow, DesignDefaultPageId(), tString());
        tString wCssError;
        SetDesignCss(sWindow, DefaultDesignCss(), wCssError);
        DesignPagesFinish(sWindow);
        return true;
    }

    namespace {

        void RefreshDesignTree(tWindow* sWindow);

    }

    void RefreshDesignXml(tWindow* sWindow) {
        if (sWindow == nullptr) {
            return;
        }
        RefreshDesignTree(sWindow);
        tDesignPick* wPick = sWindow->FindWidget<tDesignPick>("DesignPick");
        RefreshBoxModel(sWindow, (wPick == nullptr) ? nullptr : wPick->Selected());
        tTab* wTab = sWindow->FindWidget<tTab>("XmlTab");
        if ((wTab == nullptr) || !wTab->Selected()) {
            return;
        }
        tTextEditor* wEditor = sWindow->FindWidget<tTextEditor>("XmlView");
        if (wEditor == nullptr) {
            return;
        }
        tString wXml = DesignToXml(sWindow);
        tString wShown;
        for (tChar wChar : Utf16ToUtf8(wEditor->Text())) {
            if (wChar != '\r') {
                wShown += wChar;
            }
        }
        if (wShown != wXml) {
            wEditor->Text(Utf8ToUtf16(wXml));
        }
    }

    namespace {

        // Set while the tree is rebuilt, or while a click in the tree is applied.
        // ClearItems deletes the item of a signal, so a click must not rebuild.
        // The same flag stops that click from selecting the row a second time.
        tBool& TreeBusy() {
            static tBool sBusy = false;
            return sBusy;
        }

        // One node of the document tree. The item owns it and deletes it.
        // The widget stays with the page: this only remembers which one the row is.
        struct tDocNode : public tVirtualClass {
            tWidget* m_Widget;
            // -1 for the Window row. A page index for a page row and for its widgets.
            tInt m_Page;
            // Id of a page row. Kept here so a folded page stays folded after another page goes.
            tString m_PageId;
            tDocNode(tWidget* sWidget, tInt sPage, const tString& sPageId = tString())
                : m_Widget(sWidget), m_Page(sPage), m_PageId(sPageId) {}
        };

        // Same icons as the palette rows, so a button looks like a button in both lists.
        const tChar* TagSvg(const tString& sTag) {
            if (sTag == "label") return "font";
            if (sTag == "button") return "button";
            if (sTag == "togglebutton") return "togglebutton";
            if (sTag == "editor") return "input";
            if (sTag == "check") return "check";
            if (sTag == "radio") return "check-circle";
            if (sTag == "switch") return "switch-on";
            if (sTag == "listbox") return "list-ol";
            if (sTag == "combobox") return "combobox";
            if (sTag == "slider") return "slider";
            if (sTag == "scrollview") return "arrows";
            if (sTag == "splitter") return "splitter";
            if (sTag == "tabcontrol") return "tabs";
            if (sTag == "tab") return "tabs";
            if (sTag == "calendar") return "calendar";
            if (sTag == "treeview") return "list-ol";
            if (sTag == "menu") return "list-ol";
            if (sTag == "menuapp") return "list-ol";
            if (sTag == "fontcombobox") return "font";
            if (sTag == "color_picker") return "calendar";
            if (sTag == "clock") return "calendar";
            if (sTag == "popup") return "group";
            if (sTag == "modal") return "group";
            return "group";
        }

        // "button  Start  \"Hello\"". The text is shortened so a long label stays one row.
        tString NodeLabel(tWidget* sWidget) {
            tString wLabel = DesignTagOf(sWidget);
            if (!sWidget->Id().empty()) {
                wLabel += "  " + sWidget->Id();
            }
            tString wClass = sWidget->SubClass();
            if ((wClass != "") && (wClass != kPlacedClass)) {
                wLabel += "  ." + wClass;
            }
            tString wText;
            if (!sWidget->PropertyText("text", wText) || wText.empty()) {
                return wLabel;
            }
            tString wShort;
            for (tChar wChar : wText) {
                if ((wChar == '\n') || (wChar == '\r') || (wChar == '\t')) {
                    wChar = ' ';
                }
                if (wShort.size() >= 32) {
                    wShort += "...";
                    break;
                }
                wShort += wChar;
            }
            return wLabel + "  \"" + wShort + "\"";
        }

        void CollectCollapsed(tTreeViewItem* sItem, std::vector<tWidget*>& sWidgets, std::vector<tString>& sPages) {
            if (sItem == nullptr) {
                return;
            }
            tDocNode* wNode = dynamic_cast<tDocNode*>(sItem->Object());
            if ((wNode != nullptr) && !sItem->Expanded()) {
                if (wNode->m_Widget != nullptr) {
                    sWidgets.push_back(wNode->m_Widget);
                } else if (wNode->m_Page >= 0) {
                    sPages.push_back(wNode->m_PageId);
                }
            }
            for (tInt wIndex = 0; wIndex < sItem->ChildCount(); ++wIndex) {
                CollectCollapsed(sItem->ChildAt(wIndex), sWidgets, sPages);
            }
        }

        tTreeViewItem* FindNode(tTreeViewItem* sItem, tWidget* sWidget, tInt sPage) {
            if (sItem == nullptr) {
                return nullptr;
            }
            tDocNode* wNode = dynamic_cast<tDocNode*>(sItem->Object());
            if (wNode != nullptr) {
                if (sWidget != nullptr) {
                    if (wNode->m_Widget == sWidget) {
                        return sItem;
                    }
                } else if ((wNode->m_Widget == nullptr) && (wNode->m_Page == sPage)) {
                    return sItem;
                }
            }
            for (tInt wIndex = 0; wIndex < sItem->ChildCount(); ++wIndex) {
                tTreeViewItem* wFound = FindNode(sItem->ChildAt(wIndex), sWidget, sPage);
                if (wFound != nullptr) {
                    return wFound;
                }
            }
            return nullptr;
        }

        void HighlightNode(tTreeView* sTree, tTreeViewItem* sItem) {
            tVectorTreeViewItem wItems;
            if (sItem != nullptr) {
                wItems.push_back(sItem);
            }
            sTree->SetHighlighted(wItems, sItem);
            if (sItem != nullptr) {
                sTree->RevealSelect();
            }
        }

        // The placed widgets under a page, in the same order as the file.
        void AddPlaced(tTreeView* sTree, tTreeViewItem* sParent, tWidget* sRoot, tInt sPage,
                const std::vector<tWidget*>& sCollapsed) {
            if (sRoot == nullptr) {
                return;
            }
            tWidget::tVectorWidget wChildren;
            sRoot->RenumOrder(wChildren);
            for (tWidget* wChild : wChildren) {
                if (!IsPlaced(wChild)) {
                    continue;
                }
                tDocNode* wNode = new tDocNode(wChild, sPage);
                tTreeViewItem* wItem = sTree->AddItem(NodeLabel(wChild), wNode, sParent);
                if (wItem == nullptr) {
                    // AddItem did not take the node, so it still belongs here.
                    delete wNode;
                    continue;
                }
                wItem->Svg(TagSvg(DesignTagOf(wChild)));
                AddPlaced(sTree, wItem, wChild, sPage, sCollapsed);
                if (std::find(sCollapsed.begin(), sCollapsed.end(), wChild) != sCollapsed.end()) {
                    sTree->Collapse(wItem);
                }
            }
        }

        tWidget* SelectedDesign(tWindow* sWindow) {
            tDesignPick* wPick = (sWindow == nullptr) ? nullptr : sWindow->FindWidget<tDesignPick>("DesignPick");
            return (wPick == nullptr) ? nullptr : wPick->Selected();
        }

        void RefreshDesignTree(tWindow* sWindow) {
            if ((sWindow == nullptr) || TreeBusy()) {
                return;
            }
            tTab* wTab = sWindow->FindWidget<tTab>("TreeTab");
            if ((wTab == nullptr) || !wTab->Selected()) {
                return;
            }
            tTreeView* wTree = sWindow->FindWidget<tTreeView>("DocTree");
            if (wTree == nullptr) {
                return;
            }
            std::vector<tWidget*> wCollapsedWidgets;
            std::vector<tString> wCollapsedPages;
            for (tInt wIndex = 0; wIndex < wTree->RootCount(); ++wIndex) {
                CollectCollapsed(wTree->RootAt(wIndex), wCollapsedWidgets, wCollapsedPages);
            }
            tWidget* wSelected = SelectedDesign(sWindow);
            tInt wPage = DesignPageIndex();
            TreeBusy() = true;
            wTree->ClearItems();
            tTreeViewItem* wWindow = wTree->AddItem("Window", new tDocNode(nullptr, -1), nullptr);
            for (tInt wIndex = 0; wIndex < DesignPageCount(); ++wIndex) {
                tString wId = DesignPageId(wIndex);
                tTreeViewItem* wPageItem = wTree->AddItem(wId, new tDocNode(nullptr, wIndex, wId), wWindow);
                AddPlaced(wTree, wPageItem, DesignPageRoot(sWindow, wIndex), wIndex, wCollapsedWidgets);
                if (std::find(wCollapsedPages.begin(), wCollapsedPages.end(), wId) != wCollapsedPages.end()) {
                    wTree->Collapse(wPageItem);
                }
            }
            tTreeViewItem* wHighlight = nullptr;
            if ((wWindow != nullptr) && (wSelected != nullptr)) {
                wHighlight = FindNode(wWindow, wSelected, -1);
            }
            if ((wHighlight == nullptr) && (wWindow != nullptr)) {
                wHighlight = FindNode(wWindow, nullptr, wPage);
            }
            HighlightNode(wTree, wHighlight);
            TreeBusy() = false;
        }

        // The row can sit on a hidden tab, or past the edge of a scroll view.
        // Tabs are shown outermost first, so the page that appears is laid out
        // before the one inside it. Scroll views then move innermost first.
        void RevealPlaced(tWidget* sRoot, tWidget* sWidget) {
            if ((sRoot == nullptr) || (sWidget == nullptr) || (sWidget == sRoot)) {
                return;
            }
            std::vector<tTab*> wTabs;
            for (tWidget* wLook = sWidget; (wLook != nullptr) && (wLook != sRoot); wLook = wLook->Parent()) {
                tTab* wTab = dynamic_cast<tTab*>(wLook);
                if (wTab != nullptr) {
                    wTabs.push_back(wTab);
                }
            }
            for (auto wTab = wTabs.rbegin(); wTab != wTabs.rend(); ++wTab) {
                tTabControl* wControl = dynamic_cast<tTabControl*>((*wTab)->Parent());
                if (wControl == nullptr) {
                    continue;
                }
                for (tInt wIndex = 0; wIndex < wControl->Count(); ++wIndex) {
                    if (wControl->Tab(wIndex) == *wTab) {
                        wControl->Select(wIndex);
                        break;
                    }
                }
            }
            for (tWidget* wAncestor = sWidget->Parent(); (wAncestor != nullptr) && (wAncestor != sRoot); wAncestor = wAncestor->Parent()) {
                wAncestor->EnsureVisible(sWidget);
            }
            if (sWidget->Window() != nullptr) {
                sWidget->Window()->Invalidate();
            }
        }

        // A page row shows that page. A widget row shows its page, then selects it.
        void OnTreeItem(tWindow* sWindow, tTreeViewItem* sItem) {
            if (TreeBusy() || (sWindow == nullptr) || (sItem == nullptr)) {
                return;
            }
            tDocNode* wNode = dynamic_cast<tDocNode*>(sItem->Object());
            if (wNode == nullptr) {
                return;
            }
            TreeBusy() = true;
            tBool wShown = true;
            if ((wNode->m_Page >= 0) && (wNode->m_Page != DesignPageIndex())) {
                wShown = DesignPageSelect(sWindow, wNode->m_Page);
            }
            if (wShown && (wNode->m_Widget != nullptr)) {
                tWidget* wRoot = DesignPageRoot(sWindow, wNode->m_Page);
                if ((wRoot != nullptr) && WidgetInside(wRoot, wNode->m_Widget)) {
                    DesignSelect(sWindow, wNode->m_Widget);
                    RevealPlaced(wRoot, wNode->m_Widget);
                }
            } else if (wShown) {
                DesignSelect(sWindow, nullptr);
            }
            TreeBusy() = false;
            if (!wShown) {
                SyncDesignTree(sWindow, SelectedDesign(sWindow));
            }
        }

        // Width of the side pane while XML is showing, and the width to put back afterwards.
        const tChar* const kXmlPaletteWidth = "480px";
        tString& SavedPaletteWidth() {
            static tString sWidth;
            return sWidth;
        }

        void FitPalette(tWindow* sWindow, tBool sXml) {
            tWidget* wPalette = sWindow->FindWidget<tWidget>("Palette");
            if (wPalette == nullptr) {
                return;
            }
            if (sXml) {
                if (SavedPaletteWidth().empty()) {
                    tString wWidth;
                    wPalette->PropertyText("width", wWidth);
                    SavedPaletteWidth() = wWidth.empty() ? tString("220px") : wWidth;
                }
                wPalette->SetPropertyText("width", kXmlPaletteWidth);
            } else if (!SavedPaletteWidth().empty()) {
                wPalette->SetPropertyText("width", SavedPaletteWidth());
                SavedPaletteWidth().clear();
            } else {
                return;
            }
            if (wPalette->Parent() != nullptr) {
                wPalette->Parent()->ApplyFormat();
            }
        }

        // The view copies the file. Typing, paste and delete do not change it.
        // Arrows and Command+C still work.
        void KeepReadOnly(tTextEditor* sEditor) {
            sEditor->Char.Connect([](tWidget*, SkUnichar, skui::ModifierKey, tBool* sHandled) {
                if (sHandled != nullptr) {
                    *sHandled = true;
                }
            });
            sEditor->Key.Connect([](tWidget*, skui::Key sKey, skui::InputState, skui::ModifierKey sMod, tBool* sHandled) {
                tBool wCommand = (static_cast<tInt>(sMod) & static_cast<tInt>(skui::ModifierKey::kCommand)) != 0;
                tBool wBlock = (sKey == skui::Key::kBack) || (sKey == skui::Key::kDelete) || (sKey == skui::Key::kOK);
                if (wCommand && ((sKey == skui::Key::kV) || (sKey == skui::Key::kX) || (sKey == skui::Key::kY) || (sKey == skui::Key::kZ))) {
                    wBlock = true;
                }
                if (wBlock && (sHandled != nullptr)) {
                    *sHandled = true;
                }
            });
        }

        // One row of the computed list. The list item owns it.
        struct tBoxRow : public tVirtualClass {
            tBool m_Header;
            tString m_Name;
            tString m_Value;
            tBoxRow(tBool sHeader, const tString& sName, const tString& sValue)
                : m_Header(sHeader), m_Name(sName), m_Value(sValue) {}
        };

        tString TrimCopy(const tString& sText) {
            tSize wBegin = 0;
            while ((wBegin < sText.size()) && ((sText[wBegin] == ' ') || (sText[wBegin] == '\t') || (sText[wBegin] == '\r'))) {
                ++wBegin;
            }
            tSize wEnd = sText.size();
            while ((wEnd > wBegin) && ((sText[wEnd - 1] == ' ') || (sText[wEnd - 1] == '\t') || (sText[wEnd - 1] == '\r'))) {
                --wEnd;
            }
            return sText.substr(wBegin, wEnd - wBegin);
        }

        tString LowerCopy(tString sText) {
            for (tChar& wChar : sText) {
                if ((wChar >= 'A') && (wChar <= 'Z')) {
                    wChar = tChar(wChar - 'A' + 'a');
                }
            }
            return sText;
        }

        tString PxText(SkScalar sValue) {
            if (sValue < 0) {
                sValue = 0;
            }
            return std::to_string(static_cast<long>(std::lround(sValue))) + "px";
        }

        void ReadDecls(const tString& sText, std::map<tString, tString>& sValues) {
            tString wDecl;
            auto wFlush = [&]() {
                tString wItem = TrimCopy(wDecl);
                wDecl.clear();
                tSize wColon = wItem.find(':');
                if (wColon == tString::npos) {
                    return;
                }
                tString wName = TrimCopy(wItem.substr(0, wColon));
                tString wValue = TrimCopy(wItem.substr(wColon + 1));
                if (!wName.empty()) {
                    sValues[wName] = wValue;
                }
            };
            for (tChar wChar : sText) {
                if ((wChar == ';') || (wChar == '\n')) {
                    wFlush();
                } else {
                    wDecl += wChar;
                }
            }
            wFlush();
        }

        SkScalar CssPx(tWidget* sWidget, tBool sWidth) {
            SkScalar wZoom = (sWidget == nullptr) ? 1 : sWidget->Zoom();
            if (wZoom <= 0) {
                wZoom = 1;
            }
            SkScalar wSize = 0;
            if (sWidget != nullptr) {
                wSize = sWidth ? sWidget->Width() : sWidget->Height();
            }
            return wSize / wZoom;
        }

        SkScalar UnitPx(tUnitCss sUnit, SkScalar sRef) {
            if (sUnit.Empty()) {
                return 0;
            }
            return sUnit.SizePixels(sRef);
        }

        // 0 left, 1 top, 2 right, 3 bottom. A missing side uses the shorthand.
        tUnitCss RectSide(tUnitRectCss* sRect, tInt sSide) {
            if (sRect == nullptr) {
                return tUnitCss();
            }
            tUnitCss wSide;
            if (sSide == 0) wSide = sRect->Left();
            else if (sSide == 1) wSide = sRect->Top();
            else if (sSide == 2) wSide = sRect->Right();
            else wSide = sRect->Bottom();
            if (!wSide.IsNone()) {
                return wSide;
            }
            return sRect->All();
        }

        SkScalar BorderPx(tBorderRectCss* sBorder, tInt sSide, SkScalar sRef) {
            if (sBorder == nullptr) {
                return 0;
            }
            tBorderCss wSide;
            if (sSide == 0) wSide = sBorder->Left();
            else if (sSide == 1) wSide = sBorder->Top();
            else if (sSide == 2) wSide = sBorder->Right();
            else wSide = sBorder->Bottom();
            if (wSide.Empty()) {
                wSide = sBorder->All();
            }
            if (wSide.Empty()) {
                return 0;
            }
            return UnitPx(wSide.Width(), sRef);
        }

        void SetUiFont(tWidget* sWidget, SkFont& sFont, SkScalar sSize) {
            sFont.setEdging(SkFont::Edging::kSubpixelAntiAlias);
            sFont.setSize(sSize);
            if ((sWidget != nullptr) && (sWidget->Window() != nullptr) && (sWidget->Window()->FontMgr() != nullptr)) {
                sFont.setTypeface(sk_sp<SkTypeface>(sWidget->Window()->FontMgr()->matchFamilyStyle("Arial", SkFontStyle())));
            }
        }

        void DrawUiText(SkCanvas* sCanvas, const tString& sText, SkScalar sX, SkScalar sY, const SkFont& sFont, SkColor sColor) {
            if ((sCanvas == nullptr) || sText.empty()) {
                return;
            }
            SkPaint wPaint;
            wPaint.setAntiAlias(true);
            wPaint.setColor(sColor);
            sCanvas->drawSimpleText(sText.c_str(), sText.size(), SkTextEncoding::kUTF8, sX, sY, sFont, wPaint);
        }

        // The concentric margin / border / padding / content of the selection.
        class tBoxDiagram : public tWidget {
            tBool m_Has;
            SkScalar m_Margin[4];
            SkScalar m_Border[4];
            SkScalar m_Padding[4];
            SkScalar m_ContentW;
            SkScalar m_ContentH;
        public:
            tBoxDiagram() : tWidget("BoxDiagram", tDisplay::Top,
                    tUnitCss(0, tUnitMetrics::pixels), tUnitCss(0, tUnitMetrics::pixels),
                    tUnitCss(100, tUnitMetrics::percent), tUnitCss(132, tUnitMetrics::pixels), false),
                    m_Has(false), m_ContentW(0), m_ContentH(0) {
                for (tInt wSide = 0; wSide < 4; ++wSide) {
                    m_Margin[wSide] = 0;
                    m_Border[wSide] = 0;
                    m_Padding[wSide] = 0;
                }
            }

            void SetModel(const SkScalar sMargin[4], const SkScalar sBorder[4], const SkScalar sPadding[4],
                    SkScalar sContentW, SkScalar sContentH) {
                m_Has = true;
                for (tInt wSide = 0; wSide < 4; ++wSide) {
                    m_Margin[wSide] = sMargin[wSide];
                    m_Border[wSide] = sBorder[wSide];
                    m_Padding[wSide] = sPadding[wSide];
                }
                m_ContentW = sContentW;
                m_ContentH = sContentH;
                InvalidateSelf();
            }

            void ClearModel() {
                m_Has = false;
                InvalidateSelf();
            }

            void onTimer() override;
            void onPaint(SkCanvas* sCanvas) override;
        };

        void tBoxDiagram::onTimer() {
            tWindow* wWindow = Window();
            if (wWindow != nullptr) {
                wWindow->DeleteTimer(this);
            }
            tDesignPick* wPick = (wWindow == nullptr) ? nullptr : wWindow->FindWidget<tDesignPick>("DesignPick");
            RefreshBoxModel(wWindow, (wPick == nullptr) ? nullptr : wPick->Selected());
        }

        void tBoxDiagram::onPaint(SkCanvas* sCanvas) {
            tWidget::onPaint(sCanvas);
            if ((sCanvas == nullptr) || (Width() < 8) || (Height() < 8)) {
                return;
            }
            SkScalar wZoom = Zoom();
            if (wZoom <= 0) {
                wZoom = 1;
            }
            SkScalar wPad = 8 * wZoom;
            SkRect wOuter = SkRect::MakeLTRB(wPad, wPad, Width() - wPad, Height() - wPad);
            if ((wOuter.width() < 40) || (wOuter.height() < 40)) {
                return;
            }
            SkScalar wBand = 16 * wZoom;
            SkScalar wFit = std::min(wOuter.width(), wOuter.height()) / 8;
            if (wBand > wFit) {
                wBand = wFit;
            }
            SkRect wBorder = wOuter;
            wBorder.inset(wBand, wBand);
            SkRect wPadding = wBorder;
            wPadding.inset(wBand, wBand);
            SkRect wContent = wPadding;
            wContent.inset(wBand, wBand);

            auto wFill = [&](SkRect sRect, SkColor sColor) {
                SkPaint wPaint;
                wPaint.setAntiAlias(true);
                wPaint.setColor(sColor);
                sCanvas->drawRect(sRect, wPaint);
            };
            wFill(wOuter, SkColorSetRGB(0xF6, 0xD5, 0xA8));
            wFill(wBorder, SkColorSetRGB(0xFC, 0xE8, 0xA8));
            wFill(wPadding, SkColorSetRGB(0xC4, 0xDA, 0xA0));
            wFill(wContent, SkColorSetRGB(0x96, 0xBA, 0xD6));

            SkPaint wStroke;
            wStroke.setStyle(SkPaint::kStroke_Style);
            wStroke.setAntiAlias(true);
            wStroke.setStrokeWidth(wZoom);
            wStroke.setColor(SkColorSetRGB(0x8A, 0x72, 0x52));
            sCanvas->drawRect(wOuter, wStroke);

            SkFont wFont;
            SetUiFont(this, wFont, 10 * wZoom);
            SkColor wInk = SkColorSetRGB(0x3A, 0x2A, 0x16);
            auto wTag = [&](SkRect sRect, const tChar* sText) {
                DrawUiText(sCanvas, sText, sRect.fLeft + 4 * wZoom, sRect.fTop + wFont.getSize() + 1 * wZoom, wFont, wInk);
            };
            wTag(wOuter, "margin");
            wTag(wBorder, "border");
            wTag(wPadding, "padding");

            // The drawing shows the used pixels, including a length that was written in mm.
            // The unit is left off so a side band stays readable.
            auto wSideText = [&](tInt, SkScalar sValue) {
                if (!m_Has) {
                    return tString("-");
                }
                if (sValue < 0) {
                    sValue = 0;
                }
                return std::to_string(static_cast<long>(std::lround(sValue)));
            };
            auto wNumber = [&](SkRect sHost, SkRect sHole, tInt sSide, SkScalar sValue) {
                tString wText = wSideText(sSide, sValue);
                SkScalar wAdvance = wFont.measureText(wText.c_str(), wText.size(), SkTextEncoding::kUTF8);
                SkRect wSlot;
                if (sSide == 1) wSlot = SkRect::MakeLTRB(sHole.fLeft, sHost.fTop, sHole.fRight, sHole.fTop);
                else if (sSide == 3) wSlot = SkRect::MakeLTRB(sHole.fLeft, sHole.fBottom, sHole.fRight, sHost.fBottom);
                else if (sSide == 0) wSlot = SkRect::MakeLTRB(sHost.fLeft, sHole.fTop, sHole.fLeft, sHole.fBottom);
                else wSlot = SkRect::MakeLTRB(sHole.fRight, sHole.fTop, sHost.fRight, sHole.fBottom);
                DrawUiText(sCanvas, wText, wSlot.centerX() - wAdvance * 0.5f, wSlot.centerY() + wFont.getSize() * 0.35f, wFont, wInk);
            };
            wNumber(wOuter, wBorder, 1, m_Margin[1]);
            wNumber(wOuter, wBorder, 3, m_Margin[3]);
            wNumber(wOuter, wBorder, 0, m_Margin[0]);
            wNumber(wOuter, wBorder, 2, m_Margin[2]);
            wNumber(wBorder, wPadding, 1, m_Border[1]);
            wNumber(wBorder, wPadding, 3, m_Border[3]);
            wNumber(wBorder, wPadding, 0, m_Border[0]);
            wNumber(wBorder, wPadding, 2, m_Border[2]);
            wNumber(wPadding, wContent, 1, m_Padding[1]);
            wNumber(wPadding, wContent, 3, m_Padding[3]);
            wNumber(wPadding, wContent, 0, m_Padding[0]);
            wNumber(wPadding, wContent, 2, m_Padding[2]);

            tString wWidth = m_Has ? std::to_string(static_cast<long>(std::lround(m_ContentW < 0 ? 0 : m_ContentW))) : tString("-");
            tString wHeight = m_Has ? std::to_string(static_cast<long>(std::lround(m_ContentH < 0 ? 0 : m_ContentH))) : tString("-");
            tString wSize = wWidth + " x " + wHeight;
            SkScalar wAdvance = wFont.measureText(wSize.c_str(), wSize.size(), SkTextEncoding::kUTF8);
            DrawUiText(sCanvas, wSize, wContent.centerX() - wAdvance * 0.5f,
                wContent.centerY() + wFont.getSize() * 0.35f, wFont, SkColorSetRGB(0x1B, 0x24, 0x30));
        }

        tBool RowMatches(const tString& sFilter, const tString& sName, const tString& sValue) {
            if (sFilter.empty()) {
                return true;
            }
            if (LowerCopy(sName).find(sFilter) != tString::npos) {
                return true;
            }
            return LowerCopy(sValue).find(sFilter) != tString::npos;
        }

        void PaintBoxRow(tListBox* sList, tListBoxItem* sItem, SkCanvas* sCanvas, SkRect sRect) {
            tBoxRow* wRow = (sItem == nullptr) ? nullptr : dynamic_cast<tBoxRow*>(sItem->Object());
            if ((wRow == nullptr) || (sCanvas == nullptr) || (sList == nullptr)) {
                return;
            }
            SkScalar wZoom = sList->Zoom();
            if (wZoom <= 0) {
                wZoom = 1;
            }
            SkFont wFont;
            SetUiFont(sList, wFont, 12 * wZoom);
            SkScalar wY = sRect.centerY() + wFont.getSize() * 0.35f;
            if (wRow->m_Header) {
                DrawUiText(sCanvas, wRow->m_Name, sRect.fLeft, wY, wFont, SkColorSetRGB(0x5C, 0x6B, 0x7C));
                return;
            }
            DrawUiText(sCanvas, wRow->m_Name, sRect.fLeft, wY, wFont, SkColorSetRGB(0x9A, 0x34, 0x12));
            DrawUiText(sCanvas, wRow->m_Value, sRect.fLeft + sRect.width() * 0.48f, wY, wFont, SkColorSetRGB(0x1B, 0x24, 0x30));
        }

    }

    void RefreshBoxModel(tWindow* sWindow, tWidget* sWidget) {
        if (sWindow == nullptr) {
            return;
        }
        tBoxDiagram* wDiagram = sWindow->FindWidget<tBoxDiagram>("BoxDiagram");
        tListBox* wList = sWindow->FindWidget<tListBox>("BoxProps");
        if ((wDiagram == nullptr) && (wList == nullptr)) {
            return;
        }
        SkScalar wMargin[4] = { 0, 0, 0, 0 };
        SkScalar wBorder[4] = { 0, 0, 0, 0 };
        SkScalar wPadding[4] = { 0, 0, 0, 0 };
        SkScalar wContentW = 0;
        SkScalar wContentH = 0;
        std::map<tString, tString> wValues;
        if (sWidget != nullptr) {
            tFormatRoot* wRoot = sWindow->FormatRoot();
            tFormatCss* wFormat = sWidget->Format();
            if ((wFormat != nullptr) && (wRoot != nullptr)) {
                ReadDecls(wFormat->Str(wRoot, true), wValues);
                tFormatCssExtension* wExtension = wFormat->FormatExtension();
                if (wExtension != nullptr) {
                    ReadDecls(wExtension->Str(wRoot, true), wValues);
                }
                tWidget* wParent = sWidget->Parent();
                SkScalar wRefW = CssPx((wParent != nullptr) ? wParent : sWidget, true);
                SkScalar wRefH = CssPx((wParent != nullptr) ? wParent : sWidget, false);
                tUnitRectCss* wMarginCss = wFormat->Margin(wRoot);
                tUnitRectCss* wPaddingCss = wFormat->Padding(wRoot);
                tBorderRectCss* wBorderCss = wFormat->BorderRect(wRoot);
                for (tInt wSide = 0; wSide < 4; ++wSide) {
                    SkScalar wRef = ((wSide == 1) || (wSide == 3)) ? wRefH : wRefW;
                    wMargin[wSide] = UnitPx(RectSide(wMarginCss, wSide), wRef);
                    wPadding[wSide] = UnitPx(RectSide(wPaddingCss, wSide), wRef);
                    wBorder[wSide] = BorderPx(wBorderCss, wSide, wRef);
                }
            }
            wContentW = CssPx(sWidget, true) - wBorder[0] - wBorder[2] - wPadding[0] - wPadding[2];
            wContentH = CssPx(sWidget, false) - wBorder[1] - wBorder[3] - wPadding[1] - wPadding[3];
            if (wContentW < 0) wContentW = 0;
            if (wContentH < 0) wContentH = 0;
            const tChar* wNames[4] = { "left", "top", "right", "bottom" };
            for (tInt wSide = 0; wSide < 4; ++wSide) {
                wValues[tString("margin-") + wNames[wSide]] = PxText(wMargin[wSide]);
                wValues[tString("padding-") + wNames[wSide]] = PxText(wPadding[wSide]);
                wValues[tString("border-") + wNames[wSide] + "-width"] = PxText(wBorder[wSide]);
            }
            wValues["width"] = PxText(wContentW);
            wValues["height"] = PxText(wContentH);
            wValues.erase("margin");
            wValues.erase("padding");
        }
        if (wDiagram != nullptr) {
            if (sWidget == nullptr) {
                wDiagram->ClearModel();
            } else {
                wDiagram->SetModel(wMargin, wBorder, wPadding, wContentW, wContentH);
            }
        }
        if (wList == nullptr) {
            return;
        }
        tTextEditor* wFilter = sWindow->FindWidget<tTextEditor>("BoxFilter");
        tCheck* wShowAll = sWindow->FindWidget<tCheck>("BoxShowAll");
        tCheck* wGroup = sWindow->FindWidget<tCheck>("BoxGroup");
        tString wQuery = (wFilter == nullptr) ? tString() : LowerCopy(Utf16ToUtf8(wFilter->Text()));
        tBool wAll = (wShowAll != nullptr) && wShowAll->Check();
        tBool wGrouped = (wGroup != nullptr) && wGroup->Check();
        wList->ClearItems();
        if (sWidget == nullptr) {
            return;
        }
        for (const tCssGroup& wFamily : CssGroups()) {
            std::vector<tBoxRow*> wRows;
            for (const tString& wName : wFamily.m_Properties) {
                std::map<tString, tString>::iterator wFound = wValues.find(wName);
                tString wValue = (wFound == wValues.end()) ? tString() : wFound->second;
                if (!wAll && wValue.empty()) {
                    continue;
                }
                if (!RowMatches(wQuery, wName, wValue)) {
                    continue;
                }
                wRows.push_back(new tBoxRow(false, wName, wValue));
            }
            if (wRows.empty()) {
                continue;
            }
            if (wGrouped) {
                wList->AddItem("", new tBoxRow(true, wFamily.m_Name, tString()));
            }
            for (tBoxRow* wRow : wRows) {
                wList->AddItem("", wRow);
            }
        }
    }

    void SyncDesignTree(tWindow* sWindow, tWidget* sWidget) {
        if ((sWindow == nullptr) || TreeBusy()) {
            return;
        }
        tTab* wTab = sWindow->FindWidget<tTab>("TreeTab");
        if ((wTab == nullptr) || !wTab->Selected()) {
            return;
        }
        tTreeView* wTree = sWindow->FindWidget<tTreeView>("DocTree");
        if ((wTree == nullptr) || (wTree->RootCount() == 0)) {
            return;
        }
        tTreeViewItem* wRoot = wTree->RootAt(0);
        tTreeViewItem* wItem = nullptr;
        // The hit can be a part of a placed widget, such as a bar inside a scroll view.
        // The row is the placed widget, or the nearest one above the hit.
        for (tWidget* wLook = sWidget; (wLook != nullptr) && (wItem == nullptr); wLook = wLook->Parent()) {
            wItem = FindNode(wRoot, wLook, -1);
        }
        if (wItem == nullptr) {
            wItem = FindNode(wRoot, nullptr, DesignPageIndex());
        }
        // SetHighlighted does not emit ItemChanged. The flag covers RevealSelect.
        TreeBusy() = true;
        HighlightNode(wTree, wItem);
        TreeBusy() = false;
    }

    // Where a row dragged in the document tree will land. -1 inserts before the
    // row, 1 after it, 0 makes the row the parent.
    struct tTreeMark {
        tTreeViewItem* m_Item;
        tInt m_Where;
        tBool m_On;
    };

    tTreeMark& TreeMark() {
        static tTreeMark sMark{ nullptr, 0, false };
        return sMark;
    }

    tBool TreeCanHold(tWidget* sWidget) {
        if (sWidget == nullptr) {
            return false;
        }
        tString wTag = DesignTagOf(sWidget);
        return (wTag == "widget") || (wTag == "scrollview") || (wTag == "tabcontrol");
    }

    // sIndex is the slot after sMoved has been taken out of its old parent.
    tInt TreeSlot(tWidget* sParent, tWidget* sMoved, tWidget* sBefore, tBool sAfter) {
        if (sParent == nullptr) {
            return 0;
        }
        if (sBefore == nullptr) {
            tInt wIndex = sParent->ChildrenCount();
            if (sMoved->Parent() == sParent) {
                wIndex -= 1;
            }
            return wIndex;
        }
        tInt wSlot = ChildSlot(sParent, sBefore);
        if (wSlot < 0) {
            return sParent->ChildrenCount();
        }
        tInt wIndex = sAfter ? (wSlot + 1) : wSlot;
        if (sMoved->Parent() == sParent) {
            tInt wOld = ChildSlot(sParent, sMoved);
            if ((wOld >= 0) && (wOld < wIndex)) {
                wIndex -= 1;
            }
        }
        return wIndex;
    }

    // Fills the mark and the parent the drop will use. False when the row cannot take the widget.
    tBool TreeLanding(tWindow* sWindow, tTreeView* sTree, tWidget* sMoved, SkScalar sX, SkScalar sY,
            tWidget*& sParent, tInt& sIndex, tInt& sPage) {
        TreeMark().m_On = false;
        if ((sTree == nullptr) || (sMoved == nullptr) || DesignState().m_Running) {
            return false;
        }
        SkRect wRow;
        tTreeViewItem* wItem = sTree->ItemAt(sX, sY, &wRow);
        tDocNode* wNode = (wItem == nullptr) ? nullptr : dynamic_cast<tDocNode*>(wItem->Object());
        if (wNode == nullptr) {
            return false;
        }
        SkScalar wHeight = wRow.height();
        SkScalar wAlong = (wHeight > 0) ? ((sY - wRow.fTop) / wHeight) : 0.5f;
        tWidget* wParent = nullptr;
        tInt wIndex = 0;
        tInt wWhere = 0;
        if (wNode->m_Widget == nullptr) {
            // A page row takes the widget as its last child. The window row does not.
            if (wNode->m_Page < 0) {
                return false;
            }
            wParent = DesignPageRoot(sWindow, wNode->m_Page);
            wIndex = TreeSlot(wParent, sMoved, nullptr, false);
            wWhere = 0;
        } else if (TreeCanHold(wNode->m_Widget) && (wAlong > 0.25f) && (wAlong < 0.75f)
                && (wNode->m_Widget != sMoved) && !WidgetInside(sMoved, wNode->m_Widget)) {
            wParent = wNode->m_Widget;
            wIndex = TreeSlot(wParent, sMoved, nullptr, false);
            wWhere = 0;
        } else {
            wParent = wNode->m_Widget->Parent();
            tBool wAfter = wAlong >= 0.5f;
            wIndex = TreeSlot(wParent, sMoved, wNode->m_Widget, wAfter);
            wWhere = wAfter ? 1 : -1;
        }
        if ((wParent == nullptr) || (wParent == sMoved) || WidgetInside(sMoved, wParent)) {
            return false;
        }
        sParent = wParent;
        sIndex = wIndex;
        sPage = wNode->m_Page;
        TreeMark().m_Item = wItem;
        TreeMark().m_Where = wWhere;
        TreeMark().m_On = true;
        return true;
    }

    void MoveTreeWidget(tWindow* sWindow, tTreeView* sTree, tWidget* sMoved, tWidget* sParent, tInt sIndex, tInt sPage) {
        if ((sWindow == nullptr) || (sMoved == nullptr) || (sParent == nullptr)) {
            return;
        }
        tWidget* wOld = sMoved->Parent();
        tInt wOldIndex = ChildSlot(wOld, sMoved);
        if ((wOld == sParent) && (wOldIndex == sIndex)) {
            return;
        }
        // Drop the mark before any rebuild. A page change rebuilds the tree at once.
        tBool wExpand = TreeMark().m_On && (TreeMark().m_Where == 0);
        tTreeViewItem* wExpandItem = TreeMark().m_Item;
        TreeMark().m_On = false;
        tBool wSamePage = (sPage < 0) || (sPage == DesignPageIndex());
        // A page that is not showing keeps its widgets in a holder. Selecting it
        // moves them onto the page, so a drop on that page root must follow them.
        tBool wPageRoot = (sPage >= 0) && (sParent == DesignPageRoot(sWindow, sPage));
        if (!wSamePage && !DesignPageSelect(sWindow, sPage)) {
            return;
        }
        tWidget* wParent = sParent;
        if (wPageRoot) {
            wParent = DesignPageRoot(sWindow, DesignPageIndex());
        }
        if (wSamePage && wExpand && (sTree != nullptr)) {
            sTree->Expand(wExpandItem);
        }
        if ((wParent == nullptr) || !wParent->PlaceChild(sMoved, sIndex)) {
            ShowStatus(sWindow, "Cannot move " + sMoved->Id());
            return;
        }
        if ((wOld != nullptr) && (wOld != wParent)) {
            wOld->ApplyFormatUp();
        }
        wParent->ApplyFormatUp();
        sMoved->ApplyFormat();
        DesignSelect(sWindow, sMoved);
        DesignCommit(new tUndoDesignDrop(sMoved, wParent, sIndex, wOld, wOldIndex, false));
    }

    void PaintTreeMark(tTreeView* sTree, tTreeViewItem* sItem, SkCanvas* sCanvas, SkRect sRect) {
        if ((sCanvas == nullptr) || !TreeMark().m_On || (sItem != TreeMark().m_Item)) {
            return;
        }
        SkPaint wPaint;
        wPaint.setAntiAlias(true);
        wPaint.setColor(SkColorSetARGB(255, 47, 111, 237));
        if (TreeMark().m_Where == 0) {
            wPaint.setStyle(SkPaint::kStroke_Style);
            wPaint.setStrokeWidth(2);
            sCanvas->drawRect(sRect, wPaint);
            return;
        }
        SkScalar wY = (TreeMark().m_Where < 0) ? sRect.fTop : sRect.fBottom;
        wPaint.setStrokeWidth(2);
        sCanvas->drawLine(sRect.fLeft, wY, sRect.fRight, wY, wPaint);
    }

    void ConnectXmlView(tWindow* sWindow) {
        if (sWindow == nullptr) {
            return;
        }
        tTextEditor* wEditor = sWindow->FindWidget<tTextEditor>("XmlView");
        if (wEditor != nullptr) {
            KeepReadOnly(wEditor);
        }
        tTreeView* wTree = sWindow->FindWidget<tTreeView>("DocTree");
        if (wTree != nullptr) {
            wTree->ItemChanged.Connect([sWindow](tTreeView*, tTreeViewItem* sItem) {
                OnTreeItem(sWindow, sItem);
            });
            // A row drag moves that widget. The page still accepts the same drag.
            wTree->DragSource(true);
            wTree->DragPrepare.Connect([](tWidget* sWidget, tDrag* sDrag) {
                tTreeView* wView = dynamic_cast<tTreeView*>(sWidget);
                if ((wView == nullptr) || DesignState().m_Running) {
                    sDrag->Accepted(false);
                    return;
                }
                SkPoint wLocal{ 0, 0 };
                wView->PointGlobalToChild(sDrag->PressX(), sDrag->PressY(), wLocal);
                tTreeViewItem* wItem = wView->ItemAt(wLocal.fX, wLocal.fY, nullptr);
                tDocNode* wNode = (wItem == nullptr) ? nullptr : dynamic_cast<tDocNode*>(wItem->Object());
                if ((wNode == nullptr) || (wNode->m_Widget == nullptr)) {
                    sDrag->Accepted(false);
                    return;
                }
                sDrag->Kind("move");
                sDrag->Widget(wNode->m_Widget);
                sDrag->Text(wItem->Label());
                sDrag->Accepted(true);
            });
            wTree->DragHover.Connect([sWindow](tWidget* sWidget, tDrag* sDrag) {
                tTreeView* wView = dynamic_cast<tTreeView*>(sWidget);
                tWidget* wParent = nullptr;
                tInt wIndex = 0;
                tInt wPage = -1;
                tBool wOk = (sDrag->Kind() == "move") && TreeLanding(sWindow, wView, sDrag->Widget(), sDrag->HoverX(), sDrag->HoverY(), wParent, wIndex, wPage);
                sDrag->Accepted(wOk);
                if (wView != nullptr) {
                    wView->InvalidateSelf();
                }
            });
            wTree->DragLeft.Connect([](tWidget* sWidget, tDrag*) {
                TreeMark().m_On = false;
                tTreeView* wView = dynamic_cast<tTreeView*>(sWidget);
                if (wView != nullptr) {
                    wView->InvalidateSelf();
                }
            });
            wTree->Dropped.Connect([sWindow](tWidget* sWidget, tDrag* sDrag) {
                tTreeView* wView = dynamic_cast<tTreeView*>(sWidget);
                tWidget* wParent = nullptr;
                tInt wIndex = 0;
                tInt wPage = -1;
                if ((sDrag->Kind() == "move") && TreeLanding(sWindow, wView, sDrag->Widget(), sDrag->DropX(), sDrag->DropY(), wParent, wIndex, wPage)) {
                    MoveTreeWidget(sWindow, wView, sDrag->Widget(), wParent, wIndex, wPage);
                }
                TreeMark().m_On = false;
            });
            wTree->ItemPaint.Connect([](tTreeView* sTree, tTreeViewItem* sItem, SkCanvas* sCanvas, SkRect sRect) {
                PaintTreeMark(sTree, sItem, sCanvas, sRect);
            });
        }
        tWidget* wPane = sWindow->FindWidget<tWidget>("BoxPane");
        if ((wPane != nullptr) && (sWindow->FindWidget<tWidget>("BoxDiagram") == nullptr)) {
            tBoxDiagram* wDiagram = new tBoxDiagram();
            if (wPane->AddChildren(wDiagram)) {
                wPane->PlaceChild(wDiagram, 0);
                wPane->ApplyFormat();
            } else {
                delete wDiagram;
            }
        }
        tListBox* wProps = sWindow->FindWidget<tListBox>("BoxProps");
        if (wProps != nullptr) {
            wProps->ItemPaint.Connect([](tListBox* sList, tListBoxItem* sItem, SkCanvas* sCanvas, SkRect sRect) {
                PaintBoxRow(sList, sItem, sCanvas, sRect);
            });
        }
        auto wRefresh = [sWindow]() {
            tDesignPick* wPick = sWindow->FindWidget<tDesignPick>("DesignPick");
            RefreshBoxModel(sWindow, (wPick == nullptr) ? nullptr : wPick->Selected());
        };
        auto wArm = [sWindow]() {
            tBoxDiagram* wDiagram = sWindow->FindWidget<tBoxDiagram>("BoxDiagram");
            if (wDiagram != nullptr) {
                sWindow->AddTimer(wDiagram, tDuration(0.05));
            }
        };
        tTextEditor* wFilter = sWindow->FindWidget<tTextEditor>("BoxFilter");
        if (wFilter != nullptr) {
            wFilter->Char.Connect([wArm](tWidget*, SkUnichar, skui::ModifierKey, tBool*) { wArm(); });
            wFilter->Key.Connect([wArm](tWidget*, skui::Key, skui::InputState, skui::ModifierKey, tBool*) { wArm(); });
            wFilter->EditingFinished.Connect([wRefresh](tTextEditor*) { wRefresh(); });
        }
        tCheck* wShowAll = sWindow->FindWidget<tCheck>("BoxShowAll");
        if (wShowAll != nullptr) {
            wShowAll->Changed.Connect([wRefresh](tCheck*, tBool) { wRefresh(); });
        }
        tCheck* wGroup = sWindow->FindWidget<tCheck>("BoxGroup");
        if (wGroup != nullptr) {
            wGroup->Changed.Connect([wRefresh](tCheck*, tBool) { wRefresh(); });
        }
        tTabControl* wTabs = sWindow->FindWidget<tTabControl>("PaletteTabs");
        if (wTabs == nullptr) {
            return;
        }
        wTabs->Changed.Connect([sWindow](tTabControl* sTabs, tInt sIndex) {
            tTab* wTab = (sTabs == nullptr) ? nullptr : sTabs->Tab(sIndex);
            tBool wXml = (wTab != nullptr) && (wTab->Id() == "XmlTab");
            FitPalette(sWindow, wXml);
            if (wXml || ((wTab != nullptr) && (wTab->Id() == "TreeTab"))) {
                RefreshDesignXml(sWindow);
            }
        });
    }

}
