//=============================================================================
// SkScreenLayout.cpp
// Layout screen: the panes and splitters live in xml/shell.xml, this file only connects them.
//=============================================================================

#include "../../include/screens/SkScreenLayout.hpp"
#include "../../include/SkUIMain.hpp"

#include <memory>
#include <cstdlib>

#include <SkComboBox.hpp>
#include <SkFontBox.hpp>
#include <SkLabel.hpp>
#include <SkListBox.hpp>
#include <SkSplitter.hpp>
#include <SkTab.hpp>
#include <SkTextEditor.hpp>
#include <SkToggleButton.hpp>

using namespace SkRoot;

namespace SkUI {

namespace {

    // "14" for a 14pt face. The size combo lists whole points.
    tString PointLabel(tUnitCss sSize) {
        tStringStream wLabel;
        wLabel << tInt(sSize.Points() + 0.5f);
        return(wLabel.str());
    }

    // "Side: 220 px" for the status bar and the console.
    tString SizeText(tWidget* sTarget, SkScalar sSize) {
        tStringStream wText;
        wText << ((sTarget != nullptr) ? sTarget->Id() : tString("?")) << ": " << tInt(sSize + 0.5f) << " px";
        return wText.str();
    }

} // namespace

    tScreenLayout::tScreenLayout(const tString& sXmlDir) : tScreen("Layout", sXmlDir + "/shell.xml", "Layout") {}

    void tScreenLayout::onLoad() {
        ConnectSplitters();
        ConnectFiles();
        ConnectTabs();
        ConnectFontBar();
    }

    // Each splitter reports the new size of the pane it drags.
    void tScreenLayout::ConnectSplitters() {
        tWindow* wWindow = Window();
        tLabel* wConsole = Find<tLabel>("ConsoleText");
        const tChar* wIds[] = { "SideSplitter", "InspectorSplitter", "ConsoleSplitter" };
        for (const tChar* wId : wIds) {
            tSplitter* wSplitter = Find<tSplitter>(wId);
            if (wSplitter == nullptr) {
                continue;
            }
            wSplitter->Moved.Connect([wWindow, wConsole](tSplitter* sSplitter, SkScalar sSize) {
                tString wText = SizeText(sSplitter->Target(), sSize);
                ShowStatus(wWindow, "Splitter " + wText);
                if (wConsole != nullptr) {
                    wConsole->Text(wText);
                    wConsole->InvalidateSelf();
                }
            });
        }
    }

    void tScreenLayout::ConnectFiles() {
        tListBox* wFiles = Find<tListBox>("Files");
        if (wFiles == nullptr) {
            return;
        }
        tWindow* wWindow = Window();
        wFiles->ItemChanged.Connect([wWindow](tListBox*, tListBoxItem* sItem) {
            ShowStatus(wWindow, "File: " + sItem->Label());
        });
    }

    // Bold, italic, underline and the family list drive the selection of LayoutEditor1.
    void tScreenLayout::ConnectFontBar() {
        tTextEditor* wEditor = Find<tTextEditor>("LayoutEditor1");
        if (wEditor == nullptr) {
            return;
        }
        // Set while the bar mirrors the caret, so Check does not restyle the text.
        std::shared_ptr<tBool> wLock = std::make_shared<tBool>(false);
        tFontComboBox* wFonts = Find<tFontComboBox>("FontComboBox");
        if (wFonts != nullptr) {
            wFonts->FontChanged.Connect([wEditor, wLock](tFontComboBox*, tString sName) {
                if (*wLock) return;
                wEditor->FontName(sName);
            });
        }
        tComboBox* wSizes = Find<tComboBox>("FontSizeComboBox");
        if (wSizes != nullptr) {
            wSizes->SelectionChanged.Connect([wEditor, wLock](tComboBox*, tInt, tMenuItem* sItem) {
                if (*wLock || (sItem == nullptr)) return;
                tFloat wPoints = std::strtof(sItem->Label().c_str(), nullptr);
                if (wPoints <= 0) return;
                wEditor->FontSize(tUnitCss(wPoints, tUnitMetrics::points));
            });
        }
        tToggleButton* wBold = Find<tToggleButton>("BoldButton");
        if (wBold != nullptr) {
            wBold->Changed.Connect([wEditor, wLock](tToggleButton*, tBool sOn) {
                if (*wLock) return;
                wEditor->Bold(sOn);
            });
        }
        tToggleButton* wItalic = Find<tToggleButton>("ItalicButton");
        if (wItalic != nullptr) {
            wItalic->Changed.Connect([wEditor, wLock](tToggleButton*, tBool sOn) {
                if (*wLock) return;
                wEditor->Italic(sOn);
            });
        }
        tToggleButton* wUnderline = Find<tToggleButton>("UnderlineButton");
        if (wUnderline != nullptr) {
            wUnderline->Changed.Connect([wEditor, wLock](tToggleButton*, tBool sOn) {
                if (*wLock) return;
                wEditor->Underline(sOn);
            });
        }
        tToggleButton* wStrike = Find<tToggleButton>("StrikeThroughButton");
        if (wStrike != nullptr) {
            wStrike->Changed.Connect([wEditor, wLock](tToggleButton*, tBool sOn) {
                if (*wLock) return;
                wEditor->Strike(sOn);
            });
        }
        tToggleButton* wLeft = Find<tToggleButton>("AlignLeftButton");
        tToggleButton* wCenter = Find<tToggleButton>("AlignCenterButton");
        tToggleButton* wRight = Find<tToggleButton>("AlignRightButton");
        // One place writes the bar. The caret and the align clicks both go through it.
        auto wSync = [wEditor, wFonts, wSizes, wBold, wItalic, wUnderline, wStrike, wLeft, wCenter, wRight, wLock](tTextEditor*) {
            *wLock = true;
            if (wFonts != nullptr) wFonts->FontName(wEditor->FontName());
            if (wSizes != nullptr) {
                tString wLabel = PointLabel(wEditor->FontSize());
                tInt wIndex = wSizes->IndexOf(wLabel);
                if (wIndex >= 0) {
                    wSizes->Select(wIndex);
                } else {
                    // A size outside the list still has to show in the field.
                    wSizes->Select(-1);
                    wSizes->Text(wLabel);
                }
            }
            if (wBold != nullptr) wBold->Check(wEditor->Bold());
            if (wItalic != nullptr) wItalic->Check(wEditor->Italic());
            if (wUnderline != nullptr) wUnderline->Check(wEditor->Underline());
            if (wStrike != nullptr) wStrike->Check(wEditor->Strike());
            if ((wLeft != nullptr) && (wCenter != nullptr) && (wRight != nullptr)) {
                tTextAlign wAlign = wEditor->Align();
                wLeft->Check(wAlign == tTextAlign::left);
                wCenter->Check(wAlign == tTextAlign::center);
                wRight->Check(wAlign == tTextAlign::right);
            }
            *wLock = false;
        };
        if ((wLeft != nullptr) && (wCenter != nullptr) && (wRight != nullptr)) {
            // One alignment stays down. Unchecking the active one must not clear it.
            auto wSelect = [wEditor, wLock, wSync](tToggleButton* sButton, tBool sOn, tTextAlign sAlign) {
                if (*wLock) return;
                if (!sOn) {
                    *wLock = true;
                    sButton->Check(true);
                    *wLock = false;
                    return;
                }
                wEditor->Align(sAlign);
                wSync(wEditor);
            };
            wLeft->Changed.Connect([wSelect](tToggleButton* sButton, tBool sOn) { wSelect(sButton, sOn, tTextAlign::left); });
            wCenter->Changed.Connect([wSelect](tToggleButton* sButton, tBool sOn) { wSelect(sButton, sOn, tTextAlign::center); });
            wRight->Changed.Connect([wSelect](tToggleButton* sButton, tBool sOn) { wSelect(sButton, sOn, tTextAlign::right); });
        }
        wEditor->CaretMoved.Connect(wSync);
        wSync(wEditor);
    }

    void tScreenLayout::ConnectTabs() {
        tTabControl* wEditors = Find<tTabControl>("Editors");
        if (wEditors == nullptr) {
            return;
        }
        tWindow* wWindow = Window();
        wEditors->Changed.Connect([wWindow](tTabControl* sTabs, tInt sIndex) {
            tTab* wTab = sTabs->Tab(sIndex);
            tString wTitle = (wTab != nullptr) ? wTab->Text() : tString("");
            ShowStatus(wWindow, "Tab " + wTitle);
        });
    }

} // end of namespace SkUI
