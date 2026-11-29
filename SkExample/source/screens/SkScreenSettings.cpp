//=============================================================================
// SkScreenSettings.cpp
// Settings screen: the widgets live in xml/shell.xml, this file only connects them.
//=============================================================================

#include "../../include/screens/SkScreenSettings.hpp"
#include "../../include/SkUIMain.hpp"

#include <SkButton.hpp>
#include <SkCheck.hpp>
#include <SkRadio.hpp>
#include <SkSlider.hpp>
#include <SkSwitch.hpp>
#include <SkToggleButton.hpp>

using namespace SkRoot;

namespace SkUI {

namespace {

    // Label shown in the status bar: the widget text, or its id when the text is empty.
    tString ToggleLabel(tLabel* sWidget) {
        tString wLabel = sWidget->Text();
        if (wLabel.empty()) {
            wLabel = sWidget->Id();
        }
        return wLabel;
    }

} // namespace

    tScreenSettings::tScreenSettings(const tString& sXmlDir) : tScreen("Settings", sXmlDir + "/shell.xml", "Settings") {}

    void tScreenSettings::onLoad() {
        ConnectChecks();
        ConnectRadios();
        ConnectSwitches();
        ConnectToggles();
        ConnectSlider();
        ConnectNavigation();
    }

    void tScreenSettings::ConnectChecks() {
        tWindow* wWindow = Window();
        const tChar* wIds[] = { "Bold", "Italic", "Underline" };
        for (const tChar* wId : wIds) {
            tCheck* wCheck = Find<tCheck>(wId);
            if (wCheck == nullptr) {
                continue;
            }
            wCheck->Changed.Connect([wWindow](tCheck* sCheck, tBool sChecked) {
                ShowStatus(wWindow, "Check " + ToggleLabel(sCheck) + (sChecked ? ": on" : ": off"));
            });
        }
    }

    void tScreenSettings::ConnectRadios() {
        tWindow* wWindow = Window();
        const tChar* wIds[] = { "Small", "Medium", "Large" };
        for (const tChar* wId : wIds) {
            tRadio* wRadio = Find<tRadio>(wId);
            if (wRadio == nullptr) {
                continue;
            }
            wRadio->Changed.Connect([wWindow](tRadio* sRadio, tBool sChecked) {
                if (!sChecked) {
                    return;
                }
                ShowStatus(wWindow, "Radio " + ToggleLabel(sRadio));
            });
        }
    }

    void tScreenSettings::ConnectSwitches() {
        tWindow* wWindow = Window();
        const tChar* wIds[] = { "Wifi", "Bluetooth", "Night" };
        for (const tChar* wId : wIds) {
            tSwitch* wSwitch = Find<tSwitch>(wId);
            if (wSwitch == nullptr) {
                continue;
            }
            wSwitch->Changed.Connect([wWindow](tSwitch* sSwitch, tBool sChecked) {
                ShowStatus(wWindow, "Switch " + ToggleLabel(sSwitch) + (sChecked ? ": on" : ": off"));
            });
        }
    }

    void tScreenSettings::ConnectToggles() {
        tWindow* wWindow = Window();
        const tChar* wIds[] = { "BoldToggle", "ItalicToggle", "LockToggle" };
        for (const tChar* wId : wIds) {
            tToggleButton* wToggle = Find<tToggleButton>(wId);
            if (wToggle == nullptr) {
                continue;
            }
            wToggle->Changed.Connect([wWindow](tToggleButton* sToggle, tBool sChecked) {
                ShowStatus(wWindow, "Toggle " + ToggleLabel(sToggle) + (sChecked ? ": on" : ": off"));
            });
        }
    }

    // The thumb position is in the same unit as Total() (0 .. Total - MainSize).
    void tScreenSettings::ConnectSlider() {
        tSlider* wSlider = Find<tSlider>("Volume");
        if (wSlider == nullptr) {
            return;
        }
        tWindow* wWindow = Window();
        // The thumb travels 0 .. Total-MainSize. Layout zoom is (1 + window) / 2,
        // so a window zoom of 0 is 50% and a window zoom of 3 is 200%.
        SkScalar wSpan = wSlider->Total() - wSlider->MainSize();
        if (wSpan < 1) wSpan = 1;
        wSlider->Changed.Connect([wWindow, wSpan](tSlider*, SkScalar sPosition) {
            SkScalar wFactor = sPosition / wSpan;
            if (wFactor < 0) wFactor = 0;
            if (wFactor > 1) wFactor = 1;
            SkScalar wZoom = wFactor * 3;
            tInt wPercent = tInt((0.5f + 1.5f * wFactor) * 100 + 0.5f);
            tStringStream wText;
            wText << "Zoom: " << wPercent << "%";
            ShowStatus(wWindow, wText.str());

            wWindow->Zoom(wZoom);
            wWindow->Invalidate();
        });
        wSlider->Position(wSpan);
    }

    void tScreenSettings::ConnectNavigation() {
        tButton* wGoHome = Find<tButton>("GoHome");
        if (wGoHome == nullptr) {
            return;
        }
        wGoHome->Clicked.Connect([this](tButton*) { Navigate.Emit(this, "Home"); });
    }

}
