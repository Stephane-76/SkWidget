//=============================================================================
// SkDesignRules.cpp
//=============================================================================
#include "../include/SkDesignRules.hpp"
#include "../include/SkDesignCssProps.hpp"
#include "../include/SkDesignCssText.hpp"
#include "../include/SkDesignMain.hpp"
#include "../include/SkDesignStyle.hpp"
#include "../include/SkDesignUndo.hpp"

#include <SkButton.hpp>
#include <SkColorPicker.hpp>
#include <SkComboBox.hpp>
#include <SkFontBox.hpp>
#include <SkLabel.hpp>
#include <SkTreeView.hpp>
#include <SkPopup.hpp>
#include <SkTextEditor.hpp>
#include <SkToggleButton.hpp>
#include <SkUtf.hpp>
#include <SkWidgetFactory.hpp>

#include <algorithm>
#include <cstdlib>
#include <vector>

using namespace SkRoot;
using namespace SkFormat;

namespace SkUI {

namespace {

    // Declarations of one rule that have a row. A longer rule is still complete in the text view.
    const tInt kMaxDeclarations = 32;
    const tInt kRowHeight = 24;

    // Colors ==================================================================
    tInt HexDigit(tChar sChar) {
        if ((sChar >= '0') && (sChar <= '9')) {
            return sChar - '0';
        }
        if ((sChar >= 'a') && (sChar <= 'f')) {
            return sChar - 'a' + 10;
        }
        if ((sChar >= 'A') && (sChar <= 'F')) {
            return sChar - 'A' + 10;
        }
        return -1;
    }

    tInt ClampByte(tDouble sValue) {
        if (sValue < 0) {
            return 0;
        }
        if (sValue > 255) {
            return 255;
        }
        return static_cast<tInt>(sValue + 0.5);
    }

    // The color of a CSS value: #RGB, #RRGGBB, #RRGGBBAA, rgb(r, g, b) and rgba(r, g, b, a).
    // Names and var() are not read: the swatch stays empty for them.
    tBool ParseCssColor(const tString& sValue, SkColor& sColor) {
        tSize wFirst = sValue.find_first_not_of(" \t");
        if (wFirst == tString::npos) {
            return false;
        }
        tString wText = sValue.substr(wFirst, sValue.find_last_not_of(" \t") - wFirst + 1);
        if (wText[0] == '#') {
            tSize wCount = wText.size() - 1;
            if ((wCount != 3) && (wCount != 6) && (wCount != 8)) {
                return false;
            }
            tInt wDigits[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
            for (tSize wIndex = 0; wIndex < wCount; wIndex++) {
                wDigits[wIndex] = HexDigit(wText[wIndex + 1]);
                if (wDigits[wIndex] < 0) {
                    return false;
                }
            }
            if (wCount == 3) {
                sColor = SkColorSetARGB(255, wDigits[0] * 17, wDigits[1] * 17, wDigits[2] * 17);
            } else {
                tInt wAlpha = (wCount == 8) ? (wDigits[6] * 16 + wDigits[7]) : 255;
                sColor = SkColorSetARGB(wAlpha, wDigits[0] * 16 + wDigits[1], wDigits[2] * 16 + wDigits[3],
                                        wDigits[4] * 16 + wDigits[5]);
            }
            return true;
        }
        if (wText.compare(0, 3, "rgb") == 0) {
            tSize wOpen = wText.find('(');
            tSize wClose = wText.rfind(')');
            if ((wOpen == tString::npos) || (wClose == tString::npos) || (wClose < wOpen)) {
                return false;
            }
            tString wBody = wText.substr(wOpen + 1, wClose - wOpen - 1);
            tDouble wValues[4] = { 0, 0, 0, 1 };
            tInt wNumbers = 0;
            const tChar* wCursor = wBody.c_str();
            while ((*wCursor != 0) && (wNumbers < 4)) {
                while ((*wCursor == ' ') || (*wCursor == ',') || (*wCursor == '/') || (*wCursor == '\t')) {
                    wCursor++;
                }
                if (*wCursor == 0) {
                    break;
                }
                tChar* wEnd = nullptr;
                tDouble wNumber = std::strtod(wCursor, &wEnd);
                if ((wEnd == wCursor) || (*wEnd == '%')) {
                    return false;
                }
                wValues[wNumbers++] = wNumber;
                wCursor = wEnd;
            }
            if (wNumbers < 3) {
                return false;
            }
            sColor = SkColorSetARGB(ClampByte(wValues[3] * 255), ClampByte(wValues[0]), ClampByte(wValues[1]),
                                    ClampByte(wValues[2]));
            return true;
        }
        return false;
    }

    // The color as the opaque "#RRGGBB" the CSS of the design is written with.
    tString HexColor(SkColor sColor) {
        static const tChar kDigits[] = "0123456789ABCDEF";
        tString wText = "#";
        for (tInt wShift = 16; wShift >= 0; wShift -= 8) {
            tInt wByte = static_cast<tInt>((sColor >> wShift) & 0xFF);
            wText += kDigits[wByte >> 4];
            wText += kDigits[wByte & 0x0F];
        }
        return wText;
    }

    // The small square next to a color value. It shows the color, and a click opens the picker.
    class tColorSwatch : public tButton {
    private:
        SkColor m_Color;
        // False when the value is not a color this editor reads (empty, a name, var()).
        tBool   m_Valid;
    public:
        tColorSwatch(const tString& sId) :
            tButton(sId, tDisplay::Right, tUnitCss(), tUnitCss(), tUnitCss(kRowHeight, tUnitMetrics::pixels),
                    tUnitCss(100, tUnitMetrics::percent), true),
            m_Color(SK_ColorWHITE), m_Valid(false) {}

        void Swatch(tBool sValid, SkColor sColor) {
            m_Valid = sValid;
            m_Color = sColor;
            InvalidateSelf();
        }

        void onPaint(SkCanvas* sCanvas) override {
            tButton::onPaint(sCanvas);
            SkRect wRect = PaddingRect();
            if (wRect.isEmpty()) {
                return;
            }
            SkPaint wPaint;
            wPaint.setAntiAlias(true);
            if (m_Valid) {
                // White under the color, so a translucent value is still readable.
                wPaint.setColor(SK_ColorWHITE);
                sCanvas->drawRect(wRect, wPaint);
                wPaint.setColor(m_Color);
                sCanvas->drawRect(wRect, wPaint);
                return;
            }
            // No color to show: a slash.
            wPaint.setStyle(SkPaint::kStroke_Style);
            wPaint.setStrokeWidth(1.5f);
            wPaint.setColor(SkColorSetARGB(255, 197, 206, 217));
            sCanvas->drawLine(wRect.fLeft, wRect.fBottom, wRect.fRight, wRect.fTop, wPaint);
        }
    };

    struct tRuleEditor {
        tWidget*     m_Host = nullptr;
        tTreeView*   m_List = nullptr;
        tWidget*     m_RulesView = nullptr;
        tWidget*     m_TextView = nullptr;
        tTextEditor* m_Selector = nullptr;
        // The state of the selected rule (normal, :hover, ...): the end of its selector.
        tComboBox*   m_State = nullptr;
        // A name or a value is shown by a list when the engine knows the words, and by an
        // editor otherwise (a length, a color, a name the lists do not have). Both exist in
        // every row; FillRow shows one of them.
        std::vector<tWidget*>     m_Rows;
        std::vector<tTextEditor*> m_Names;
        std::vector<tTextEditor*> m_Values;
        std::vector<tComboBox*>   m_NameLists;
        std::vector<tComboBox*>   m_ValueLists;
        // The list of the installed fonts, shown instead of the editor for font-name and font-family.
        std::vector<tFontComboBox*> m_FontLists;
        std::vector<tButton*>     m_Deletes;
        // The square of each row that shows a color (color, background-color, or a custom
        // property). A click opens the shared picker.
        std::vector<tColorSwatch*> m_Swatches;
        // Font button of a custom property (--name). A click opens the shared font list.
        std::vector<tButton*>     m_FontButtons;
        // The words now in each value list, so it is refilled only when the property changes.
        std::vector<tString>      m_ValueWords;
        // One picker, in one popup, shared by every row. The row it edits is m_ColorRow
        // (-1: closed). While it is open the value text and the square follow the picker; the
        // text of the panel is written when the popup closes, and applied only by Apply.
        tPopup*       m_ColorPopup = nullptr;
        tColorPicker* m_Picker = nullptr;
        tInt          m_ColorRow = -1;
        tBool         m_ColorChanged = false;
        // One font list, in one popup, shared by every custom property. m_FontRow is the
        // declaration it writes (-1: closed).
        tPopup*       m_FontPopup = nullptr;
        tFontListBox* m_FontList = nullptr;
        tInt          m_FontRow = -1;
        // The rows are being filled: a list that changes then is not a choice of the user.
        tBool m_Filling = false;
        // Rules of the text as it is now, and the one that is selected (-1: none).
        tVectorCssRule m_Rules;
        tInt  m_Rule = -1;
        // A focus change made by this code. Leaving the field must not restore it.
        tBool m_Moving = false;
    };

    tRuleEditor& Editor() {
        static tRuleEditor wEditor;
        return wEditor;
    }

    tInt DeclarationCount() {
        tRuleEditor& wEditor = Editor();
        if ((wEditor.m_Rule < 0) || (wEditor.m_Rule >= static_cast<tInt>(wEditor.m_Rules.size()))) {
            return 0;
        }
        return static_cast<tInt>(wEditor.m_Rules[static_cast<size_t>(wEditor.m_Rule)].m_Declarations.size());
    }

    const tCssRule* SelectedRule() {
        tRuleEditor& wEditor = Editor();
        if ((wEditor.m_Rule < 0) || (wEditor.m_Rule >= static_cast<tInt>(wEditor.m_Rules.size()))) {
            return nullptr;
        }
        return &wEditor.m_Rules[static_cast<size_t>(wEditor.m_Rule)];
    }

    // An editor that never received a text has no cursor, and typing in it fails. So an empty
    // text is always written: it is what gives a new field its first document.
    void SetFieldText(tTextEditor* sField, const tString& sText) {
        if ((sField != nullptr) && (sText.empty() || (Utf16ToUtf8(sField->Text()) != sText))) {
            sField->Text(Utf8ToUtf16(sText));
        }
    }

    void SetRowShown(tWidget* sRow, tBool sShown) {
        sRow->Visible(sShown);
        sRow->SetPropertyText("height", sShown ? (std::to_string(kRowHeight) + "px") : tString("0px"));
    }

    // Row of a field: -1 for the selector, the index of the declaration (the blank row is the
    // one after the last declaration). False when the widget is not a field of this editor.
    tBool FieldRow(tWidget* sField, tInt& sRow, tBool& sIsName) {
        tRuleEditor& wEditor = Editor();
        if (sField == wEditor.m_Selector) {
            sRow = -1;
            sIsName = true;
            return true;
        }
        for (size_t wIndex = 0; wIndex < wEditor.m_Names.size(); wIndex++) {
            if (sField == wEditor.m_Names[wIndex]) {
                sRow = static_cast<tInt>(wIndex);
                sIsName = true;
                return true;
            }
            if (sField == wEditor.m_Values[wIndex]) {
                sRow = static_cast<tInt>(wIndex);
                sIsName = false;
                return true;
            }
        }
        return false;
    }

    // A custom property: a declaration whose name starts with "--".
    tBool IsCustomProperty(const tString& sName) {
        return (sName.size() >= 2) && (sName[0] == '-') && (sName[1] == '-');
    }

    // A value written between double or single quotes: "Arial".
    tBool IsQuoted(const tString& sValue) {
        return (sValue.size() >= 2) && ((sValue.front() == '"') || (sValue.front() == '\'')) &&
               (sValue.back() == sValue.front());
    }

    // The text between the quotes. A value without quotes is returned as it is.
    tString Unquote(const tString& sValue) {
        return IsQuoted(sValue) ? sValue.substr(1, sValue.size() - 2) : sValue;
    }

    tBool HasWord(const tString& sWords, const tString& sWord) {
        return (tString("|") + sWords + "|").find(tString("|") + sWord + "|") != tString::npos;
    }

    // Puts the words of a property in a value list, unless they are already there.
    void LoadValueWords(size_t sRow, const tString& sWords) {
        tRuleEditor& wEditor = Editor();
        if (wEditor.m_ValueWords[sRow] == sWords) {
            return;
        }
        tComboBox* wList = wEditor.m_ValueLists[sRow];
        wList->ClearItems();
        tSize wPos = 0;
        while (wPos < sWords.size()) {
            tSize wBar = sWords.find('|', wPos);
            tString wItem = (wBar == tString::npos) ? sWords.substr(wPos) : sWords.substr(wPos, wBar - wPos);
            if (!wItem.empty()) {
                wList->AddItem(wItem, nullptr);
            }
            if (wBar == tString::npos) {
                break;
            }
            wPos = wBar + 1;
        }
        wEditor.m_ValueWords[sRow] = sWords;
    }

    // Shows one declaration, or the blank row when both texts are empty. A part that the engine
    // has words for is a list, the rest stays an editor. The layout is not redone here.
    void FillRow(tInt sIndex, const tString& sName, const tString& sValue) {
        tRuleEditor& wEditor = Editor();
        size_t wRow = static_cast<size_t>(sIndex);
        wEditor.m_Filling = true;
        tBool wNameList = sName.empty() || CssIsProperty(sName);
        tString wWords = CssValueChoices(sName);
        tBool wValueList = !wWords.empty() && (sValue.empty() || HasWord(wWords, sValue));
        // The editors always get their text, even when hidden: it gives them a cursor.
        SetFieldText(wEditor.m_Names[wRow], sName);
        SetFieldText(wEditor.m_Values[wRow], sValue);
        wEditor.m_NameLists[wRow]->Visible(wNameList);
        wEditor.m_Names[wRow]->Visible(!wNameList);
        if (wNameList) {
            wEditor.m_NameLists[wRow]->Select(sName.empty() ? -1 : wEditor.m_NameLists[wRow]->IndexOf(sName));
        }
        // font-name and font-family are a list of the installed fonts, as long as the value is a quoted name.
        tBool wFontList = CssIsFontName(sName) && (sValue.empty() || IsQuoted(sValue));
        wEditor.m_ValueLists[wRow]->Visible(wValueList);
        wEditor.m_FontLists[wRow]->Visible(wFontList);
        wEditor.m_Values[wRow]->Visible(!wValueList && !wFontList);
        if (wValueList) {
            LoadValueWords(wRow, wWords);
            wEditor.m_ValueLists[wRow]->Select(sValue.empty() ? -1 : wEditor.m_ValueLists[wRow]->IndexOf(sValue));
        }
        if (wFontList) {
            // An empty name clears the list: the row may show another declaration than before.
            wEditor.m_FontLists[wRow]->FontName(Unquote(sValue));
        }
        // A color property, and a custom property, get the color square. A custom property
        // also gets the font button: its value may be a color or a font family.
        tBool wVariable = IsCustomProperty(sName);
        tBool wColor = CssIsColor(sName) || wVariable;
        wEditor.m_Swatches[wRow]->Visible(wColor);
        if (wColor) {
            SkColor wSkColor = SK_ColorWHITE;
            wEditor.m_Swatches[wRow]->Swatch(ParseCssColor(sValue, wSkColor), wSkColor);
        }
        wEditor.m_FontButtons[wRow]->Visible(wVariable);
        wEditor.m_Filling = false;
    }

    // The name and the value of a row as they are shown now, list or editor.
    tString RowName(size_t sRow) {
        tRuleEditor& wEditor = Editor();
        return wEditor.m_NameLists[sRow]->Visible() ? wEditor.m_NameLists[sRow]->SelectedLabel()
                                                    : Utf16ToUtf8(wEditor.m_Names[sRow]->Text());
    }

    tString RowValue(size_t sRow) {
        tRuleEditor& wEditor = Editor();
        if (wEditor.m_FontLists[sRow]->Visible()) {
            // The list holds the bare name. The CSS value is the quoted one.
            tString wFont = wEditor.m_FontLists[sRow]->FontName();
            return wFont.empty() ? tString() : ("\"" + wFont + "\"");
        }
        return wEditor.m_ValueLists[sRow]->Visible() ? wEditor.m_ValueLists[sRow]->SelectedLabel()
                                                     : Utf16ToUtf8(wEditor.m_Values[sRow]->Text());
    }

    // The widget that takes the keys for the name or the value of a row.
    tWidget* NameWidget(size_t sRow) {
        tRuleEditor& wEditor = Editor();
        return wEditor.m_NameLists[sRow]->Visible() ? static_cast<tWidget*>(wEditor.m_NameLists[sRow])
                                                    : static_cast<tWidget*>(wEditor.m_Names[sRow]);
    }

    tWidget* ValueWidget(size_t sRow) {
        tRuleEditor& wEditor = Editor();
        if (wEditor.m_FontLists[sRow]->Visible()) {
            return wEditor.m_FontLists[sRow];
        }
        return wEditor.m_ValueLists[sRow]->Visible() ? static_cast<tWidget*>(wEditor.m_ValueLists[sRow])
                                                     : static_cast<tWidget*>(wEditor.m_Values[sRow]);
    }

    // The states a rule can have. The engine reads these pseudo classes at the end of a selector
    // (".button:hover"). The state list shows "normal" first, then these in order.
    const tChar* const kStates[] = { ":hover", ":focus", ":active", ":disabled", ":enabled" };
    const tInt kStateCount = 5;

    // 0 when the selector has no state, 1..kStateCount for kStates, -1 when the list cannot
    // edit it: a combinator, a pseudo the list does not know, or more than one state
    // (".btn:active:hover", ".a:hover .b"). sBase is the selector without its single state.
    tInt StateOf(const tString& sSelector, tString& sBase) {
        sBase.clear();
        tBool wQuote = false;
        for (tSize wIndex = 0; wIndex < sSelector.size(); wIndex++) {
            tChar wChar = sSelector[wIndex];
            if (wChar == '"') {
                wQuote = !wQuote;
                continue;
            }
            if (wQuote) {
                continue;
            }
            if ((wChar == ' ') || (wChar == '\t') || (wChar == '>') || (wChar == '+')
                || (wChar == '~') || (wChar == ',') || (wChar == '(') || (wChar == ')')
                || (wChar == '[') || (wChar == ']')) {
                return -1;
            }
        }
        sBase = sSelector;
        tInt wState = 0;
        for (tInt wIndex = 0; wIndex < kStateCount; wIndex++) {
            tString wKnown = kStates[wIndex];
            if ((sSelector.size() > wKnown.size()) &&
                (sSelector.compare(sSelector.size() - wKnown.size(), wKnown.size(), wKnown) == 0)) {
                sBase = sSelector.substr(0, sSelector.size() - wKnown.size());
                wState = wIndex + 1;
                break;
            }
        }
        // A colon left in the base is another pseudo. The list would show "normal" and lie.
        if (sBase.empty() || (sBase.find(':') != tString::npos)) {
            sBase.clear();
            return -1;
        }
        return wState;
    }

    // Where a rule sits once the sheet is sorted. :root stays in front, in the order it was
    // written. The others are grouped by selector. A known state stays after its base rule,
    // in the order of kStates, so :active still wins over :hover when both match.
    struct tRuleRank {
        tBool   m_Root;
        tString m_Key;
        tInt    m_State;
    };

    tRuleRank RankOf(const tString& sSelector) {
        tRuleRank wRank;
        wRank.m_Root = (sSelector == ":root");
        wRank.m_State = 0;
        wRank.m_Key = sSelector;
        if (wRank.m_Root) {
            return wRank;
        }
        tString wBase;
        tInt wState = StateOf(sSelector, wBase);
        if (wState >= 0) {
            wRank.m_Key = wBase;
            wRank.m_State = wState;
        }
        return wRank;
    }

    tBool RankBefore(const tRuleRank& sA, const tRuleRank& sB) {
        if (sA.m_Root != sB.m_Root) {
            return sA.m_Root;
        }
        if (sA.m_Root) {
            return false;
        }
        if (sA.m_Key != sB.m_Key) {
            return sA.m_Key < sB.m_Key;
        }
        return sA.m_State < sB.m_State;
    }

    // Rewrites sText with the rules in RankOf order. Comments between two rules move with the
    // rule that follows them. A comment before the first rule stays at the top. False when the
    // text is already in that order. sIndex, when it names a rule, becomes that rule's new index.
    tBool SortRuleText(tString& sText, tInt* sIndex) {
        tVectorCssRule wRules = ParseCssRules(sText);
        if (wRules.size() < 2) {
            return false;
        }
        std::vector<size_t> wOrder(wRules.size());
        for (size_t wIndex = 0; wIndex < wOrder.size(); wIndex++) {
            wOrder[wIndex] = wIndex;
        }
        std::stable_sort(wOrder.begin(), wOrder.end(), [&wRules](size_t sA, size_t sB) {
            return RankBefore(RankOf(wRules[sA].m_Selector), RankOf(wRules[sB].m_Selector));
        });
        tBool wSame = true;
        for (size_t wIndex = 0; wIndex < wOrder.size(); wIndex++) {
            wSame = wSame && (wOrder[wIndex] == wIndex);
        }
        if (wSame) {
            return false;
        }
        if ((sIndex != nullptr) && (*sIndex >= 0) && (*sIndex < static_cast<tInt>(wRules.size()))) {
            for (size_t wIndex = 0; wIndex < wOrder.size(); wIndex++) {
                if (static_cast<tInt>(wOrder[wIndex]) == *sIndex) {
                    *sIndex = static_cast<tInt>(wIndex);
                    break;
                }
            }
        }
        tString wOut;
        wOut.append(sText, 0, wRules[0].m_Begin);
        for (size_t wPlace = 0; wPlace < wOrder.size(); wPlace++) {
            const tCssRule& wRule = wRules[wOrder[wPlace]];
            if (wOrder[wPlace] != 0) {
                size_t wGapBegin = wRules[wOrder[wPlace] - 1].m_End;
                wOut.append(sText, wGapBegin, wRule.m_Begin - wGapBegin);
            } else if (wPlace > 0) {
                if (wOut.empty() || (wOut.back() != '\n')) {
                    wOut += '\n';
                }
                if ((wOut.size() < 2) || (wOut[wOut.size() - 2] != '\n')) {
                    wOut += '\n';
                }
            }
            wOut.append(sText, wRule.m_Begin, wRule.m_End - wRule.m_Begin);
        }
        wOut.append(sText, wRules.back().m_End, tString::npos);
        sText.swap(wOut);
        return true;
    }

    // Shows the selected rule: its selector, its declarations, and one blank row to add another.
    void FillFields() {
        tRuleEditor& wEditor = Editor();
        const tCssRule* wRule = SelectedRule();
        wEditor.m_Selector->Enabled(wRule != nullptr);
        SetFieldText(wEditor.m_Selector, (wRule != nullptr) ? wRule->m_Selector : tString());
        if (wEditor.m_State != nullptr) {
            tString wBase;
            tInt wState = -1;
            if (wRule != nullptr) {
                wState = StateOf(wRule->m_Selector, wBase);
            }
            tBool wWasFilling = wEditor.m_Filling;
            wEditor.m_Filling = true;
            wEditor.m_State->Enabled(wState >= 0);
            wEditor.m_State->Select(wState);
            wEditor.m_Filling = wWasFilling;
        }
        tInt wCount = DeclarationCount();
        for (tInt wIndex = 0; wIndex < kMaxDeclarations; wIndex++) {
            size_t wRow = static_cast<size_t>(wIndex);
            tBool wShown = (wRule != nullptr) && (wIndex <= wCount);
            SetRowShown(wEditor.m_Rows[wRow], wShown);
            wEditor.m_Deletes[wRow]->Visible(wRule != nullptr && wIndex < wCount);
            if (wRule != nullptr && wIndex < wCount) {
                FillRow(wIndex, wRule->m_Declarations[wRow].m_Name, wRule->m_Declarations[wRow].m_Value);
            } else {
                FillRow(wIndex, tString(), tString());
            }
        }
        wEditor.m_Host->ApplyFormat();
        wEditor.m_Host->Invalidate();
    }

    // Puts the text of the model back into one field. The blank row is cleared only on Escape.
    void RestoreField(tTextEditor* sField, tBool sClearBlank) {
        tRuleEditor& wEditor = Editor();
        tInt wRow = 0;
        tBool wIsName = false;
        const tCssRule* wRule = SelectedRule();
        if ((wRule == nullptr) || !FieldRow(sField, wRow, wIsName)) {
            return;
        }
        if (wRow < 0) {
            SetFieldText(sField, wRule->m_Selector);
        } else if (wRow < DeclarationCount()) {
            const tCssDeclaration& wDeclaration = wRule->m_Declarations[static_cast<size_t>(wRow)];
            SetFieldText(sField, wIsName ? wDeclaration.m_Name : wDeclaration.m_Value);
        } else if (sClearBlank) {
            FillRow(wRow, tString(), tString());
            wEditor.m_Host->ApplyFormat();
            wEditor.m_Host->Invalidate();
        }
    }

    void FocusField(tWindow* sWindow, tWidget* sField) {
        if ((sWindow == nullptr) || (sField == nullptr)) {
            return;
        }
        Editor().m_Moving = true;
        sWindow->Focus(sField);
        Editor().m_Moving = false;
    }

    // The rule a tree row edits. The tree owns it and deletes it with the row.
    class tRuleRef : public tVirtualClass {
    public:
        tInt m_Index;
        tRuleRef(tInt sIndex) : tVirtualClass(), m_Index(sIndex) {}
    };

    tInt RuleIndex(tTreeViewItem* sItem) {
        if (sItem == nullptr) {
            return -1;
        }
        tRuleRef* wRef = dynamic_cast<tRuleRef*>(sItem->Object());
        return (wRef != nullptr) ? wRef->m_Index : -1;
    }

    // One selector, and the rules of its states. A state is a child row labeled ":hover".
    // Two rules with the same selector (two :root) stay two rows.
    struct tRuleGroup {
        tString m_Base;
        tInt    m_Rule = -1;
        tInt    m_State[kStateCount];
        tRuleGroup() : m_Base(), m_Rule(-1) {
            for (tInt wIndex = 0; wIndex < kStateCount; wIndex++) {
                m_State[wIndex] = -1;
            }
        }
    };

    // Fills the tree from the rules, in their current order. Selects the row of m_Rule.
    void FillRuleTree(tTreeView* sTree) {
        sTree->ClearItems();
        std::vector<tRuleGroup> wGroups;
        for (tInt wIndex = 0; wIndex < static_cast<tInt>(Editor().m_Rules.size()); wIndex++) {
            tString wBase;
            tInt wState = StateOf(Editor().m_Rules[static_cast<size_t>(wIndex)].m_Selector, wBase);
            tBool wOwnRow = (wState <= 0);
            if (wOwnRow) {
                wBase = Editor().m_Rules[static_cast<size_t>(wIndex)].m_Selector;
            }
            tRuleGroup* wGroup = nullptr;
            for (tRuleGroup& wHave : wGroups) {
                tBool wFree = wOwnRow ? (wHave.m_Rule < 0) : true;
                if (wFree && (wHave.m_Base == wBase)) {
                    wGroup = &wHave;
                    break;
                }
            }
            if (wGroup == nullptr) {
                wGroups.push_back(tRuleGroup());
                wGroup = &wGroups.back();
                wGroup->m_Base = wBase;
            }
            if (wOwnRow) {
                wGroup->m_Rule = wIndex;
            } else {
                wGroup->m_State[wState - 1] = wIndex;
            }
        }
        tTreeViewItem* wSelected = nullptr;
        tInt wWanted = Editor().m_Rule;
        for (const tRuleGroup& wGroup : wGroups) {
            tRuleRef* wRef = (wGroup.m_Rule >= 0) ? new tRuleRef(wGroup.m_Rule) : nullptr;
            tTreeViewItem* wParent = sTree->AddItem(wGroup.m_Base, wRef);
            if (wGroup.m_Rule == wWanted) {
                wSelected = wParent;
            }
            for (tInt wState = 0; wState < kStateCount; wState++) {
                if (wGroup.m_State[wState] < 0) {
                    continue;
                }
                tTreeViewItem* wChild = sTree->AddItem(kStates[wState], new tRuleRef(wGroup.m_State[wState]), wParent);
                if (wGroup.m_State[wState] == wWanted) {
                    wSelected = wChild;
                }
            }
        }
        sTree->CollapseAll();
        sTree->ApplyFormat();
        if (wSelected != nullptr) {
            sTree->SelectItem(wSelected);
        }
    }

    // Reads the rules from the text, fills the tree, and selects sSelect (-1 keeps the current one).
    void Reload(tWindow* sWindow, tInt sSelect) {
        tRuleEditor& wEditor = Editor();
        if (wEditor.m_List == nullptr) {
            return;
        }
        tInt wKeep = (sSelect >= 0) ? sSelect : wEditor.m_Rule;
        tString wText = DesignCssText(sWindow);
        if (SortRuleText(wText, (wKeep >= 0) ? &wKeep : nullptr)) {
            CommitDesignCss(sWindow, wText);
        }
        wEditor.m_Rules = ParseCssRules(DesignCssText(sWindow));
        tInt wCount = static_cast<tInt>(wEditor.m_Rules.size());
        wEditor.m_Rule = (wCount == 0) ? -1 : ((wKeep < 0) ? 0 : ((wKeep >= wCount) ? wCount - 1 : wKeep));
        // SelectItem emits ItemChanged. The fields are filled once, below.
        wEditor.m_Filling = true;
        FillRuleTree(wEditor.m_List);
        wEditor.m_Filling = false;
        FillFields();
    }

    // The new text becomes the CSS of the design, the styles are applied, and the view follows.
    void WriteText(tWindow* sWindow, const tString& sText, tInt sSelect) {
        CommitDesignCss(sWindow, sText);
        Reload(sWindow, sSelect);
    }

    // A state was chosen in the state list: the selector of the selected rule ends with it, and
    // the state it had is replaced.
    void StateChanged(tWindow* sWindow) {
        tRuleEditor& wEditor = Editor();
        const tCssRule* wRule = SelectedRule();
        if ((wRule == nullptr) || wEditor.m_Filling || (wEditor.m_State == nullptr)) {
            return;
        }
        tInt wChoice = wEditor.m_State->Select();
        if ((wChoice < 0) || (wChoice > kStateCount)) {
            return;
        }
        tString wBase;
        if (StateOf(wRule->m_Selector, wBase) < 0) {
            return;
        }
        tString wSelector = wBase + ((wChoice == 0) ? "" : kStates[wChoice - 1]);
        if (wSelector == wRule->m_Selector) {
            return;
        }
        tString wText = DesignCssText(sWindow);
        if (!CssSetSelector(wText, wEditor.m_Rule, wSelector)) {
            ShowStatus(sWindow, "Not a valid selector");
            Reload(sWindow, -1);
            return;
        }
        WriteText(sWindow, wText, -1);
    }

    // + State: a new empty rule for the selector of the selected rule in the first state it does
    // not have yet (:hover, then :focus, :active, :disabled, :enabled), and it is selected.
    void AddStateRule(tWindow* sWindow) {
        const tCssRule* wRule = SelectedRule();
        if (wRule == nullptr) {
            ShowStatus(sWindow, "No rule selected");
            return;
        }
        tString wBase;
        if (StateOf(wRule->m_Selector, wBase) < 0) {
            ShowStatus(sWindow, "State applies to one selector, with a single state at its end");
            return;
        }
        tString wText = DesignCssText(sWindow);
        tVectorCssRule wRules = ParseCssRules(wText);
        tString wSelector;
        for (tInt wIndex = 0; wIndex < kStateCount && wSelector.empty(); wIndex++) {
            tString wCandidate = wBase + kStates[wIndex];
            tBool wTaken = false;
            for (const tCssRule& wOther : wRules) {
                wTaken = wTaken || (wOther.m_Selector == wCandidate);
            }
            if (!wTaken) {
                wSelector = wCandidate;
            }
        }
        if (wSelector.empty()) {
            ShowStatus(sWindow, "Every state of " + wBase + " has a rule");
            return;
        }
        if (!CssAddRule(wText, wSelector)) {
            ShowStatus(sWindow, "Not a valid selector");
            return;
        }
        tInt wLast = static_cast<tInt>(ParseCssRules(wText).size()) - 1;
        WriteText(sWindow, wText, wLast);
        // The first thing to write in it is a declaration.
        FocusField(sWindow, NameWidget(0));
        ShowStatus(sWindow, "Rule " + wSelector + " added");
    }

    // The blank row becomes a declaration of the selected rule.
    void AddDeclaration(tWindow* sWindow, const tString& sName, const tString& sValue) {
        tString wText = DesignCssText(sWindow);
        if (!CssAddDeclaration(wText, Editor().m_Rule, sName, sValue)) {
            ShowStatus(sWindow, "Not a valid declaration");
            return;
        }
        WriteText(sWindow, wText, -1);
        // The next blank row is ready for another one.
        if (DeclarationCount() < kMaxDeclarations) {
            FocusField(sWindow, NameWidget(static_cast<size_t>(DeclarationCount())));
        }
    }

    // A property was chosen in the name list of a row. Rows from DeclarationCount() on are the
    // blank row.
    void NameListChanged(tWindow* sWindow, size_t sRow) {
        tRuleEditor& wEditor = Editor();
        if ((SelectedRule() == nullptr) || wEditor.m_Filling) {
            return;
        }
        tString wName = RowName(sRow);
        if (wName.empty()) {
            return;
        }
        tInt wRow = static_cast<tInt>(sRow);
        if (wRow < DeclarationCount()) {
            tString wText = DesignCssText(sWindow);
            if (!CssSetName(wText, wEditor.m_Rule, wRow, wName)) {
                ShowStatus(sWindow, "Not a valid declaration");
                return;
            }
            WriteText(sWindow, wText, -1);
            return;
        }
        // A value typed before the name is kept when this property takes it.
        tString wValue = RowValue(sRow);
        tString wWords = CssValueChoices(wName);
        if (!wValue.empty() && (wWords.empty() || HasWord(wWords, wValue))) {
            AddDeclaration(sWindow, wName, wValue);
            return;
        }
        // The value comes next, as a list or as an editor, whichever the property needs.
        FillRow(wRow, wName, tString());
        wEditor.m_Host->ApplyFormat();
        wEditor.m_Host->Invalidate();
        FocusField(sWindow, ValueWidget(sRow));
    }

    // A word was chosen in the value list of a row.
    void ValueListChanged(tWindow* sWindow, size_t sRow) {
        tRuleEditor& wEditor = Editor();
        if ((SelectedRule() == nullptr) || wEditor.m_Filling) {
            return;
        }
        tString wValue = RowValue(sRow);
        if (wValue.empty()) {
            return;
        }
        tInt wRow = static_cast<tInt>(sRow);
        if (wRow >= DeclarationCount()) {
            tString wName = RowName(sRow);
            if (wName.empty()) {
                FocusField(sWindow, NameWidget(sRow));
                return;
            }
            AddDeclaration(sWindow, wName, wValue);
            return;
        }
        tString wText = DesignCssText(sWindow);
        if (!CssSetValue(wText, wEditor.m_Rule, wRow, wValue)) {
            ShowStatus(sWindow, "Not a valid declaration");
            return;
        }
        WriteText(sWindow, wText, -1);
    }

    // A font was chosen in the font list of a row. Like the color, it is written in the text of
    // the panel and waits for Apply, which applies it and records the undo step.
    void FontListChanged(tWindow* sWindow, size_t sRow) {
        tRuleEditor& wEditor = Editor();
        if ((SelectedRule() == nullptr) || wEditor.m_Filling) {
            return;
        }
        tString wValue = RowValue(sRow);
        if (wValue.empty()) {
            return;
        }
        tInt wRow = static_cast<tInt>(sRow);
        tString wText = DesignCssText(sWindow);
        tBool wOk = false;
        if (wRow >= DeclarationCount()) {
            tString wName = RowName(sRow);
            if (wName.empty()) {
                FocusField(sWindow, NameWidget(sRow));
                return;
            }
            wOk = CssAddDeclaration(wText, wEditor.m_Rule, wName, wValue);
        } else {
            wOk = CssSetValue(wText, wEditor.m_Rule, wRow, wValue);
        }
        if (!wOk) {
            ShowStatus(sWindow, "Not a valid declaration");
            return;
        }
        StageDesignCss(sWindow, wText);
        Reload(sWindow, -1);
    }

    void DeleteDeclaration(tWindow* sWindow, size_t sRow) {
        tRuleEditor& wEditor = Editor();
        const tCssRule* wRule = SelectedRule();
        tInt wRow = static_cast<tInt>(sRow);
        if ((wRule == nullptr) || (wRow >= DeclarationCount())) {
            return;
        }
        tString wRemoved = wRule->m_Declarations[sRow].m_Name;
        tString wText = DesignCssText(sWindow);
        if (!CssDeleteDeclaration(wText, wEditor.m_Rule, wRow)) {
            return;
        }
        WriteText(sWindow, wText, -1);
        ShowStatus(sWindow, "Removed " + wRemoved);
    }

    // Return in a field. The selector and the existing declarations are written. The blank
    // row adds a declaration once it has a name and a value.
    void CommitField(tWindow* sWindow, tTextEditor* sField) {
        tRuleEditor& wEditor = Editor();
        const tCssRule* wRule = SelectedRule();
        tInt wRow = 0;
        tBool wIsName = false;
        if ((wRule == nullptr) || !FieldRow(sField, wRow, wIsName)) {
            return;
        }
        tString wText = DesignCssText(sWindow);
        tString wValue = Utf16ToUtf8(sField->Text());
        if (wRow < 0) {
            if (wValue == wRule->m_Selector) {
                return;
            }
            if (!CssSetSelector(wText, wEditor.m_Rule, wValue)) {
                ShowStatus(sWindow, "Not a valid selector");
                return;
            }
            WriteText(sWindow, wText, -1);
            return;
        }
        size_t wIndex = static_cast<size_t>(wRow);
        tString wName = RowName(wIndex);
        tString wContent = RowValue(wIndex);
        if (wRow >= DeclarationCount()) {
            // The blank row. One half alone moves to the other half.
            if (wName.empty() || wContent.empty()) {
                FocusField(sWindow, wName.empty() ? NameWidget(wIndex) : ValueWidget(wIndex));
                return;
            }
            AddDeclaration(sWindow, wName, wContent);
            return;
        }
        const tCssDeclaration& wDeclaration = wRule->m_Declarations[wIndex];
        if (wName.empty() || wContent.empty()) {
            // An emptied name or value removes the declaration.
            tString wRemoved = wDeclaration.m_Name;
            if (!CssDeleteDeclaration(wText, wEditor.m_Rule, wRow)) {
                return;
            }
            WriteText(sWindow, wText, -1);
            FocusField(sWindow, NameWidget(static_cast<size_t>(DeclarationCount())));
            ShowStatus(sWindow, "Removed " + wRemoved);
            return;
        }
        // The value first: the name edit moves nothing before it.
        tBool wOk = true;
        if (wContent != wDeclaration.m_Value) {
            wOk = CssSetValue(wText, wEditor.m_Rule, wRow, wContent);
        }
        if (wOk && (wName != wDeclaration.m_Name)) {
            wOk = CssSetName(wText, wEditor.m_Rule, wRow, wName);
        }
        if (!wOk) {
            ShowStatus(sWindow, "Not a valid declaration");
            return;
        }
        WriteText(sWindow, wText, -1);
    }

    // Color picker ============================================================

    // The square of a row was clicked: the picker opens under it with the color of the value.
    void OpenColorPopup(tWidget* sAnchor, size_t sRow) {
        tRuleEditor& wEditor = Editor();
        if ((wEditor.m_ColorPopup == nullptr) || (wEditor.m_Picker == nullptr) || (SelectedRule() == nullptr) ||
            wEditor.m_ColorPopup->IsOpen()) {
            return;
        }
        // A value that is not a color (empty, a name) starts from white.
        SkColor wColor = SK_ColorWHITE;
        if (!ParseCssColor(RowValue(sRow), wColor)) {
            wColor = SK_ColorWHITE;
        }
        wEditor.m_ColorRow = static_cast<tInt>(sRow);
        wEditor.m_ColorChanged = false;
        // Giving the picker its first color is not a choice of the user.
        wEditor.m_Filling = true;
        wEditor.m_Picker->Color(wColor);
        wEditor.m_Filling = false;
        wEditor.m_ColorPopup->Open(sAnchor);
    }

    // The picker moved: the text and the square show the color, nothing is written yet.
    void ColorPicked(SkColor sColor) {
        tRuleEditor& wEditor = Editor();
        if (wEditor.m_Filling || (wEditor.m_ColorRow < 0)) {
            return;
        }
        size_t wRow = static_cast<size_t>(wEditor.m_ColorRow);
        wEditor.m_ColorChanged = true;
        SetFieldText(wEditor.m_Values[wRow], HexColor(sColor));
        wEditor.m_Swatches[wRow]->Swatch(true, sColor);
        wEditor.m_Host->Invalidate();
    }

    // Puts the row back as the model has it (Escape in the popup).
    void RestoreRow(size_t sRow) {
        tRuleEditor& wEditor = Editor();
        const tCssRule* wRule = SelectedRule();
        tInt wRow = static_cast<tInt>(sRow);
        if ((wRule != nullptr) && (wRow < DeclarationCount())) {
            FillRow(wRow, wRule->m_Declarations[sRow].m_Name, wRule->m_Declarations[sRow].m_Value);
        } else {
            // The blank row keeps its property: only the value goes back to empty.
            FillRow(wRow, RowName(sRow), tString());
        }
        wEditor.m_Host->Invalidate();
    }

    // The popup closed. Any way out but Escape keeps the color: the declaration is written in
    // the text of the panel, but not applied. Apply applies it and records the undo step.
    void ColorPopupClosed(const tString& sAction) {
        tRuleEditor& wEditor = Editor();
        tInt wRow = wEditor.m_ColorRow;
        tBool wChanged = wEditor.m_ColorChanged;
        wEditor.m_ColorRow = -1;
        wEditor.m_ColorChanged = false;
        if ((wRow < 0) || (SelectedRule() == nullptr)) {
            return;
        }
        size_t wIndex = static_cast<size_t>(wRow);
        if (!wChanged || (sAction == "cancel")) {
            if (wChanged) {
                RestoreRow(wIndex);
            }
            return;
        }
        tWindow* wWindow = wEditor.m_Host->Window();
        tString wHex = HexColor(wEditor.m_Picker->Color());
        tString wText = DesignCssText(wWindow);
        tBool wOk = false;
        if (wRow < DeclarationCount()) {
            wOk = CssSetValue(wText, wEditor.m_Rule, wRow, wHex);
        } else {
            // The blank row becomes a declaration. The focus stays where it is.
            tString wName = RowName(wIndex);
            wOk = !wName.empty() && CssAddDeclaration(wText, wEditor.m_Rule, wName, wHex);
        }
        if (!wOk) {
            RestoreRow(wIndex);
            ShowStatus(wWindow, "Not a valid declaration");
            return;
        }
        // Like text typed in the text view: the styles and the undo step wait for Apply.
        StageDesignCss(wWindow, wText);
        Reload(wWindow, -1);
    }

    // The shared popup and its picker. They wait, hidden, under sHome until a square is clicked.
    void BuildColorPopup(tWidget* sHome) {
        tRuleEditor& wEditor = Editor();
        tWidgetFactory::RegisterWidgets();
        tPopup* wPopup = new tPopup("R_ColorPopup", tDisplay::Absolute, tUnitCss(), tUnitCss(),
                                    tUnitCss(200, tUnitMetrics::pixels), tUnitCss(200, tUnitMetrics::pixels), false);
        tColorPicker* wPicker = dynamic_cast<tColorPicker*>(tWidgetFactory::CreateWidget("color_picker"));
        if (wPicker == nullptr) {
            delete wPopup;
            return;
        }
        wPicker->Id("R_ColorPicker");
        wPicker->Display(tDisplay::Client);
        wPopup->AddChildren(wPicker);
        // A click outside validates the color. Escape (the default "cancel") gives it up.
        wPopup->OutsideAction("ok");
        wPopup->Visible(false);
        sHome->AddChildren(wPopup);
        wPicker->Changed.Connect([](tColorPicker*, SkColor sColor) { ColorPicked(sColor); });
        wPopup->Closed.Connect([](tModal*, tString sAction) { ColorPopupClosed(sAction); });
        wEditor.m_ColorPopup = wPopup;
        wEditor.m_Picker = wPicker;
    }

    // Writes a quoted family into the declaration and refreshes the rows. Apply is what
    // applies it and records the undo step.
    void WriteFontValue(tWindow* sWindow, size_t sRow, const tString& sValue) {
        tRuleEditor& wEditor = Editor();
        if ((SelectedRule() == nullptr) || sValue.empty()) {
            return;
        }
        tInt wRow = static_cast<tInt>(sRow);
        tString wText = DesignCssText(sWindow);
        tBool wOk = false;
        if (wRow >= DeclarationCount()) {
            tString wName = RowName(sRow);
            if (wName.empty()) {
                FocusField(sWindow, NameWidget(sRow));
                return;
            }
            wOk = CssAddDeclaration(wText, wEditor.m_Rule, wName, sValue);
        } else {
            wOk = CssSetValue(wText, wEditor.m_Rule, wRow, sValue);
        }
        if (!wOk) {
            ShowStatus(sWindow, "Not a valid declaration");
            return;
        }
        StageDesignCss(sWindow, wText);
        Reload(sWindow, -1);
    }

    // A row of the shared font list was chosen. The family is written quoted, like font-name.
    void FontPicked(const tString& sName) {
        tRuleEditor& wEditor = Editor();
        if (wEditor.m_Filling || sName.empty() || (wEditor.m_FontRow < 0) || (wEditor.m_Host == nullptr)) {
            return;
        }
        tInt wRow = wEditor.m_FontRow;
        wEditor.m_FontRow = -1;
        tString wValue = "\"" + sName + "\"";
        if ((wEditor.m_FontPopup != nullptr) && wEditor.m_FontPopup->IsOpen()) {
            wEditor.m_FontPopup->Close("ok");
        }
        WriteFontValue(wEditor.m_Host->Window(), static_cast<size_t>(wRow), wValue);
    }

    // One click on a family writes it. Enter does the same. The scrollbar is a child, so a
    // drag on it does not come through this handler.
    class tRuleFontList : public tFontListBox {
    public:
        tRuleFontList() :
            tFontListBox("R_FontPopupList", tDisplay::Client, tUnitCss(), tUnitCss(), tUnitCss(), tUnitCss(), true) {}

        tBool onMouseDown(SkScalar sX, SkScalar sY, skui::ModifierKey sModifierKey) override {
            tBool wOk = tFontListBox::onMouseDown(sX, sY, sModifierKey);
            if (SelectIndex() >= 0) {
                FontPicked(FontName());
            }
            return wOk;
        }

        tBool onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) override {
            if ((sState == skui::InputState::kDown) && (sKey == skui::Key::kOK)) {
                if (SelectIndex() >= 0) {
                    FontPicked(FontName());
                }
                return true;
            }
            return tFontListBox::onKey(sKey, sState, sModifierKey);
        }
    };

    // The font button of a custom property was clicked: the list opens under it.
    void OpenFontPopup(tWidget* sAnchor, size_t sRow) {
        tRuleEditor& wEditor = Editor();
        if ((wEditor.m_FontPopup == nullptr) || (wEditor.m_FontList == nullptr) || (SelectedRule() == nullptr) ||
            wEditor.m_FontPopup->IsOpen()) {
            return;
        }
        wEditor.m_FontRow = static_cast<tInt>(sRow);
        // Selecting the current family is not a choice of the user.
        wEditor.m_Filling = true;
        tString wValue = RowValue(sRow);
        if (IsQuoted(wValue)) {
            wEditor.m_FontList->FontName(Unquote(wValue));
            wEditor.m_FontList->RevealSelect();
        }
        wEditor.m_Filling = false;
        wEditor.m_FontPopup->Open(sAnchor);
    }

    // The shared font popup. It waits, hidden, under sHome until a font button is clicked.
    void BuildFontPopup(tWidget* sHome) {
        tRuleEditor& wEditor = Editor();
        tPopup* wPopup = new tPopup("R_FontPopup", tDisplay::Absolute, tUnitCss(), tUnitCss(),
                                    tUnitCss(240, tUnitMetrics::pixels), tUnitCss(280, tUnitMetrics::pixels), false);
        tRuleFontList* wList = new tRuleFontList();
        // Item rows use .fontlist.item. The popup frame supplies the box.
        wList->SubClass("fontlist");
        wPopup->AddChildren(wList);
        wPopup->OutsideAction("cancel");
        wPopup->Visible(false);
        wPopup->Opened.Connect([](tModal*) {
            if (Editor().m_FontList != nullptr) {
                Editor().m_FontList->RevealSelect();
            }
        });
        sHome->AddChildren(wPopup);
        wEditor.m_FontPopup = wPopup;
        wEditor.m_FontList = wList;
    }

    // Up and Down walk the fields of the selected rule, in screen order: the selector,
    // the state, then each declaration's name and value, including the blank row.
    // A list still changes with the mouse. Typed text stays until Return, except the
    // selector, which is written when the field is left.
    void FocusRuleStep(tWidget* sField, tInt sStep) {
        if ((sField == nullptr) || (sStep == 0)) {
            return;
        }
        tWindow* wWindow = sField->Window();
        if (wWindow == nullptr) {
            return;
        }
        tRuleEditor& wEditor = Editor();
        if (sField == wEditor.m_Selector) {
            CommitField(wWindow, wEditor.m_Selector);
            const tCssRule* wRule = SelectedRule();
            // An invalid selector is left in the field: stay on it.
            if ((wRule == nullptr) || (Utf16ToUtf8(wEditor.m_Selector->Text()) != wRule->m_Selector)) {
                return;
            }
        }
        tWidget::tVectorWidget wFields;
        auto wAdd = [&wFields](tWidget* sWidget) {
            if ((sWidget != nullptr) && sWidget->Visible() && sWidget->IsEnabled() && sWidget->Focusable()) {
                wFields.push_back(sWidget);
            }
        };
        wAdd(wEditor.m_Selector);
        wAdd(wEditor.m_State);
        if (SelectedRule() != nullptr) {
            tInt wLast = DeclarationCount();
            for (tInt wIndex = 0; (wIndex <= wLast) && (wIndex < kMaxDeclarations); wIndex++) {
                size_t wRow = static_cast<size_t>(wIndex);
                wAdd(NameWidget(wRow));
                wAdd(ValueWidget(wRow));
            }
        }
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
        if ((wNext < 0) || (wNext >= static_cast<tInt>(wFields.size()))) {
            return;
        }
        FocusField(wWindow, wFields[static_cast<size_t>(wNext)]);
    }

    tTextEditor* MakeField(const tString& sId) {
        tTextEditor* wField = dynamic_cast<tTextEditor*>(tWidgetFactory::CreateWidget("editor"));
        if (wField == nullptr) {
            return nullptr;
        }
        wField->Id(sId);
        wField->SubClass("prop_field");
        wField->Display(tDisplay::Client);
        // Leaving a field puts the model back, like the property fields. Return is what writes.
        wField->EditingFinished.Connect([](tTextEditor* sEditor) {
            if (!Editor().m_Moving) {
                // The selector is written when the field is left: a state chosen right after
                // typing it (".button", then ":active") must apply to what was typed.
                if (sEditor == Editor().m_Selector) {
                    CommitField(sEditor->Window(), sEditor);
                }
                RestoreField(sEditor, false);
            }
        });
        wField->Key.Connect([](tWidget* sWidget, skui::Key sKey, skui::InputState sState, skui::ModifierKey, tBool* sHandled) {
            if (sState != skui::InputState::kDown) {
                return;
            }
            tTextEditor* wEditor = dynamic_cast<tTextEditor*>(sWidget);
            if (wEditor == nullptr) {
                return;
            }
            if (sKey == skui::Key::kOK) {
                CommitField(wEditor->Window(), wEditor);
            } else if (sKey == skui::Key::kEscape) {
                RestoreField(wEditor, true);
            } else if ((sKey == skui::Key::kUp) || (sKey == skui::Key::kDown)) {
                FocusRuleStep(wEditor, (sKey == skui::Key::kDown) ? 1 : -1);
            } else {
                return;
            }
            if (sHandled != nullptr) {
                *sHandled = true;
            }
        });
        wField->Char.Connect([](tWidget*, SkUnichar sChar, skui::ModifierKey, tBool* sHandled) {
            // Escape is also delivered as a character. It must not be inserted.
            if ((sChar == 0x1B) && (sHandled != nullptr)) {
                *sHandled = true;
            }
        });
        return wField;
    }

    // A drop-down list in the style of the property fields. Its words come with FillRow.
    tComboBox* MakeList(const tString& sId) {
        tComboBox* wList = dynamic_cast<tComboBox*>(tWidgetFactory::CreateWidget("combobox"));
        if (wList == nullptr) {
            return nullptr;
        }
        wList->Id(sId);
        wList->SubClass("prop_field");
        wList->Display(tDisplay::Client);
        wList->SvgDropDown("chevron_down");
        wList->MenuClass("menu");
        // Up and Down move to the previous or next field. The list still changes with the mouse.
        wList->Key.Connect([](tWidget* sWidget, skui::Key sKey, skui::InputState sState, skui::ModifierKey, tBool* sHandled) {
            if (sState != skui::InputState::kDown) {
                return;
            }
            if ((sKey != skui::Key::kUp) && (sKey != skui::Key::kDown)) {
                return;
            }
            FocusRuleStep(sWidget, (sKey == skui::Key::kDown) ? 1 : -1);
            if (sHandled != nullptr) {
                *sHandled = true;
            }
        });
        return wList;
    }

    tWidget* MakeRow(const tString& sId) {
        tWidget* wRow = tWidgetFactory::CreateWidget("widget");
        if (wRow == nullptr) {
            return nullptr;
        }
        wRow->Id(sId);
        wRow->SubClass("prop_row");
        wRow->Display(tDisplay::Top);
        wRow->UnitWidth(tUnitCss(100, tUnitMetrics::percent));
        wRow->UnitHeight(tUnitCss(kRowHeight, tUnitMetrics::pixels));
        return wRow;
    }

    tLabel* MakeLabel(const tString& sId, const tString& sClass, const tString& sText) {
        tLabel* wLabel = dynamic_cast<tLabel*>(tWidgetFactory::CreateWidget("label"));
        if (wLabel == nullptr) {
            return nullptr;
        }
        wLabel->Id(sId);
        wLabel->SubClass(sClass);
        wLabel->Text(sText);
        return wLabel;
    }

    void BuildFields(tWidget* sHost) {
        tRuleEditor& wEditor = Editor();
        tWidgetFactory::RegisterWidgets();
        // Selector.
        tWidget* wSelectorRow = MakeRow("R_SelectorRow");
        tLabel* wSelectorLabel = MakeLabel("R_SelectorLabel", "prop_label", "selector");
        wEditor.m_Selector = MakeField("R_Selector");
        if ((wSelectorRow == nullptr) || (wSelectorLabel == nullptr) || (wEditor.m_Selector == nullptr)) {
            return;
        }
        wSelectorLabel->Display(tDisplay::Left);
        wSelectorLabel->UnitWidth(tUnitCss(90, tUnitMetrics::pixels));
        wSelectorLabel->UnitHeight(tUnitCss(100, tUnitMetrics::percent));
        wSelectorRow->AddChildren(wSelectorLabel);
        wSelectorRow->AddChildren(wEditor.m_Selector);
        sHost->AddChildren(wSelectorRow);
        // State: the pseudo class at the end of the selector, written for the user.
        tWidget* wStateRow = MakeRow("R_StateRow");
        tLabel* wStateLabel = MakeLabel("R_StateLabel", "prop_label", "state");
        tComboBox* wState = MakeList("R_State");
        if ((wStateRow != nullptr) && (wStateLabel != nullptr) && (wState != nullptr)) {
            wStateLabel->Display(tDisplay::Left);
            wStateLabel->UnitWidth(tUnitCss(90, tUnitMetrics::pixels));
            wStateLabel->UnitHeight(tUnitCss(100, tUnitMetrics::percent));
            wState->Placeholder("custom");
            wState->AddItem("normal", nullptr);
            for (tInt wIndex = 0; wIndex < kStateCount; wIndex++) {
                wState->AddItem(kStates[wIndex], nullptr);
            }
            wState->SelectionChanged.Connect([](tComboBox* sList, tInt, tMenuItem*) { StateChanged(sList->Window()); });
            wStateRow->AddChildren(wStateLabel);
            wStateRow->AddChildren(wState);
            sHost->AddChildren(wStateRow);
            wEditor.m_State = wState;
        } else {
            delete wStateRow;
            delete wStateLabel;
            delete wState;
        }
        // Band of the declarations.
        tWidget* wBand = MakeRow("R_Band");
        tLabel* wTitle = MakeLabel("R_BandLabel", "prop_family", "Declarations");
        if ((wBand != nullptr) && (wTitle != nullptr)) {
            wBand->UnitHeight(tUnitCss(20, tUnitMetrics::pixels));
            wTitle->Display(tDisplay::Client);
            wBand->AddChildren(wTitle);
            sHost->AddChildren(wBand);
        }
        // One pair of fields per declaration, plus the blank one. They stay for the life of the
        // window: a row that is not used is hidden, so no field is deleted from its own handler.
        for (tInt wIndex = 0; wIndex < kMaxDeclarations; wIndex++) {
            tString wSuffix = std::to_string(wIndex);
            size_t wRowIndex = static_cast<size_t>(wIndex);
            tWidget* wRow = MakeRow("R_Row_" + wSuffix);
            tWidget* wNameCell = MakeRow("R_NameCell_" + wSuffix);
            tWidget* wValueCell = MakeRow("R_ValueCell_" + wSuffix);
            tTextEditor* wName = MakeField("R_Name_" + wSuffix);
            tTextEditor* wValue = MakeField("R_Value_" + wSuffix);
            tComboBox* wNameList = MakeList("R_NameList_" + wSuffix);
            tComboBox* wValueList = MakeList("R_ValueList_" + wSuffix);
            tButton* wDelete = dynamic_cast<tButton*>(tWidgetFactory::CreateWidget("button"));
            tColorSwatch* wSwatch = new tColorSwatch("R_Swatch_" + wSuffix);
            if ((wRow == nullptr) || (wNameCell == nullptr) || (wValueCell == nullptr) || (wName == nullptr) ||
                (wValue == nullptr) || (wNameList == nullptr) || (wValueList == nullptr) || (wDelete == nullptr)) {
                delete wSwatch;
                return;
            }
            // Hidden until the property is a color. It sits on the right edge of the value cell, the
            // value editor takes the rest.
            wSwatch->SubClass("color_swatch");
            wSwatch->Visible(false);
            wSwatch->Clicked.Connect([wRowIndex](tButton* sButton) { OpenColorPopup(sButton, wRowIndex); });
            // Font picker of a custom property. Hidden until the name starts with "--".
            // It sits just left of the color square; both are on the right edge of the value.
            tButton* wFontButton = new tButton("R_FontBtn_" + wSuffix, tDisplay::Right, tUnitCss(), tUnitCss(),
                                               tUnitCss(kRowHeight, tUnitMetrics::pixels),
                                               tUnitCss(100, tUnitMetrics::percent), true);
            wFontButton->SubClass("button_tool");
            wFontButton->Visible(false);
            wFontButton->SvgKey("font");
            wFontButton->Clicked.Connect([wRowIndex](tButton* sButton) { OpenFontPopup(sButton, wRowIndex); });
            // The fonts of the system, for font-name and font-family. Its drop-down is only built when it opens.
            tFontComboBox* wFontList = new tFontComboBox("R_FontList_" + wSuffix, tDisplay::Client, tUnitCss(),
                                                         tUnitCss(), tUnitCss(), tUnitCss(), true);
            wFontList->SubClass("prop_field");
            wFontList->Visible(false);
            // Up and Down move to the previous or next field. The list still changes with the mouse.
            wFontList->Key.Connect([](tWidget* sWidget, skui::Key sKey, skui::InputState sState, skui::ModifierKey, tBool* sHandled) {
                if (sState != skui::InputState::kDown) {
                    return;
                }
                if ((sKey != skui::Key::kUp) && (sKey != skui::Key::kDown)) {
                    return;
                }
                FocusRuleStep(sWidget, (sKey == skui::Key::kDown) ? 1 : -1);
                if (sHandled != nullptr) {
                    *sHandled = true;
                }
            });
            wFontList->FontChanged.Connect([wRowIndex](tFontComboBox* sList, tString) {
                FontListChanged(sList->Window(), wRowIndex);
            });
            // The name takes the left part, the delete button the right edge, the value the rest.
            // In a cell the editor and the list overlap; FillRow shows one of them.
            wNameCell->Display(tDisplay::Left);
            wNameCell->UnitWidth(tUnitCss(48, tUnitMetrics::percent));
            wNameCell->UnitHeight(tUnitCss(100, tUnitMetrics::percent));
            wValueCell->Display(tDisplay::Client);
            wValueCell->UnitWidth(tUnitCss(100, tUnitMetrics::percent));
            wValueCell->UnitHeight(tUnitCss(100, tUnitMetrics::percent));
            wDelete->Id("R_Delete_" + wSuffix);
            wDelete->SubClass("button_tool");
            wDelete->Display(tDisplay::Right);
            wDelete->UnitWidth(tUnitCss(kRowHeight, tUnitMetrics::pixels));
            wDelete->UnitHeight(tUnitCss(100, tUnitMetrics::percent));
            wDelete->SvgKey("trash");
            wDelete->Clicked.Connect([wRowIndex](tButton* sButton) { DeleteDeclaration(sButton->Window(), wRowIndex); });
            wNameList->SelectionChanged.Connect([wRowIndex](tComboBox* sList, tInt, tMenuItem*) {
                NameListChanged(sList->Window(), wRowIndex);
            });
            wValueList->SelectionChanged.Connect([wRowIndex](tComboBox* sList, tInt, tMenuItem*) {
                ValueListChanged(sList->Window(), wRowIndex);
            });
            // The longest property names do not fit in the width of the name column.
            wNameList->MenuWidth(tUnitCss(240, tUnitMetrics::pixels));
            // The popup shows a dozen names and scrolls (wheel, Up, Down) for the others.
            wNameList->MenuMaxItems(12);
            wValueList->MenuMaxItems(12);
            // Families first. A family opens the list of its properties.
            wNameList->MenuSvgSubMenu("chevron_right");
            for (const tCssGroup& wGroup : CssGroups()) {
                tMenuItem* wFamily = wNameList->AddItem(wGroup.m_Name, nullptr);
                for (const tString& wProperty : wGroup.m_Properties) {
                    wFamily->AddItem(wProperty, nullptr);
                }
            }
            wNameCell->AddChildren(wName);
            wNameCell->AddChildren(wNameList);
            wValueCell->AddChildren(wSwatch);
            wValueCell->AddChildren(wFontButton);
            wValueCell->AddChildren(wValue);
            wValueCell->AddChildren(wValueList);
            wValueCell->AddChildren(wFontList);
            wRow->AddChildren(wNameCell);
            wRow->AddChildren(wDelete);
            wRow->AddChildren(wValueCell);
            sHost->AddChildren(wRow);
            wEditor.m_Rows.push_back(wRow);
            wEditor.m_Names.push_back(wName);
            wEditor.m_Values.push_back(wValue);
            wEditor.m_NameLists.push_back(wNameList);
            wEditor.m_ValueLists.push_back(wValueList);
            wEditor.m_FontLists.push_back(wFontList);
            wEditor.m_Deletes.push_back(wDelete);
            wEditor.m_Swatches.push_back(wSwatch);
            wEditor.m_FontButtons.push_back(wFontButton);
            wEditor.m_ValueWords.push_back(tString());
        }
    }

    // The rules view replaces the text view. Both fill the same area.
    void ShowRulesView(tWindow* sWindow, tBool sRules) {
        tRuleEditor& wEditor = Editor();
        if ((wEditor.m_RulesView == nullptr) || (wEditor.m_TextView == nullptr)) {
            return;
        }
        wEditor.m_RulesView->Visible(sRules);
        wEditor.m_TextView->Visible(!sRules);
        // A view that was hidden when the window was laid out has no place yet.
        if (wEditor.m_RulesView->Parent() != nullptr) {
            wEditor.m_RulesView->Parent()->ApplyFormat();
        }
        if (sRules) {
            Reload(sWindow, -1);
            sWindow->Focus(wEditor.m_List);
        } else {
            sWindow->Focus(wEditor.m_TextView);
        }
        sWindow->Invalidate();
    }

    tString NewSelector(const tString& sText) {
        tVectorCssRule wRules = ParseCssRules(sText);
        for (tInt wNumber = 1;; wNumber++) {
            tString wSelector = (wNumber == 1) ? tString(".new_rule") : (".new_rule" + std::to_string(wNumber));
            tBool wTaken = false;
            for (const tCssRule& wRule : wRules) {
                wTaken = wTaken || (wRule.m_Selector == wSelector);
            }
            if (!wTaken) {
                return wSelector;
            }
        }
    }

} // namespace

    void ConnectRuleEditor(tWindow* sWindow) {
        tRuleEditor& wEditor = Editor();
        wEditor = tRuleEditor();
        wEditor.m_Host = sWindow->FindWidget<tWidget>("StyleRuleProps");
        wEditor.m_List = sWindow->FindWidget<tTreeView>("StyleRuleList");
        wEditor.m_RulesView = sWindow->FindWidget<tWidget>("StyleRules");
        wEditor.m_TextView = sWindow->FindWidget<tWidget>("StyleEditor");
        if ((wEditor.m_Host == nullptr) || (wEditor.m_List == nullptr) || (wEditor.m_RulesView == nullptr) || (wEditor.m_TextView == nullptr)) {
            return;
        }
        BuildFields(wEditor.m_Host);
        if (wEditor.m_Selector == nullptr || wEditor.m_Rows.size() != static_cast<size_t>(kMaxDeclarations)) {
            return;
        }
        BuildColorPopup(wEditor.m_RulesView);
        BuildFontPopup(wEditor.m_RulesView);
        wEditor.m_List->ItemChanged.Connect([](tTreeView*, tTreeViewItem* sItem) {
            if (Editor().m_Filling) {
                return;
            }
            Editor().m_Rule = RuleIndex(sItem);
            FillFields();
        });
        tToggleButton* wMode = sWindow->FindWidget<tToggleButton>("StyleRulesMode");
        if (wMode != nullptr) {
            wMode->Changed.Connect([sWindow](tToggleButton*, tBool sOn) { ShowRulesView(sWindow, sOn); });
        }
        tButton* wAdd = sWindow->FindWidget<tButton>("RuleAdd");
        if (wAdd != nullptr) {
            wAdd->Clicked.Connect([sWindow](tButton*) {
                tString wText = DesignCssText(sWindow);
                if (!CssAddRule(wText, NewSelector(wText))) {
                    return;
                }
                tInt wLast = static_cast<tInt>(ParseCssRules(wText).size()) - 1;
                WriteText(sWindow, wText, wLast);
                // The selector is the first thing to change in a new rule.
                FocusField(sWindow, Editor().m_Selector);
            });
        }
        tButton* wAddState = sWindow->FindWidget<tButton>("RuleAddState");
        if (wAddState != nullptr) {
            wAddState->Clicked.Connect([sWindow](tButton*) { AddStateRule(sWindow); });
        }
        tButton* wDelete = sWindow->FindWidget<tButton>("RuleDelete");
        if (wDelete != nullptr) {
            wDelete->Clicked.Connect([sWindow](tButton*) {
                tString wText = DesignCssText(sWindow);
                tInt wRule = Editor().m_Rule;
                if (!CssDeleteRule(wText, wRule)) {
                    ShowStatus(sWindow, "No rule selected");
                    return;
                }
                WriteText(sWindow, wText, wRule);
            });
        }
        // The text view is the one shown at start.
        wEditor.m_RulesView->Visible(false);
        FillFields();
    }

    tBool SeedTypeRule(tWindow* sWindow, const tString& sClass) {
        if ((sWindow == nullptr) || sClass.empty()) {
            return false;
        }
        tString wSelector = "." + sClass;
        tString wBefore = DesignCssText(sWindow);
        for (const tCssRule& wRule : ParseCssRules(wBefore)) {
            if (wRule.m_Selector == wSelector) {
                return false;
            }
        }
        // The look the designer gave to every placed widget. It is now a rule the user can edit.
        // No background: a widget without one shows the background of the page (#Root).
        const std::vector<std::pair<tString, tString>> kSeed = {
            { "color", "#1A1A1A" },
            { "border", "1px solid #98bff3" },
            { "margin", "3px" },
            { "text-align", "left" },
            { "vertical-align", "middle" },
        };
        tString wText = wBefore;
        if (!wText.empty() && (wText.back() != '\n')) {
            wText += "\n";
        }
        if (!CssAddRule(wText, wSelector)) {
            return false;
        }
        tInt wLast = static_cast<tInt>(ParseCssRules(wText).size()) - 1;
        for (const auto& wDeclaration : kSeed) {
            if (!CssAddDeclaration(wText, wLast, wDeclaration.first, wDeclaration.second)) {
                return false;
            }
        }
        // The style writes the text, applies it and records one undo step.
        CommitDesignCss(sWindow, wText);
        DesignCommitStyle(wBefore, DesignCssText(sWindow));
        Reload(sWindow, -1);
        return true;
    }

    void RefreshRuleEditor(tWindow* sWindow) {
        tRuleEditor& wEditor = Editor();
        if ((wEditor.m_RulesView != nullptr) && wEditor.m_RulesView->Visible()) {
            Reload(sWindow, -1);
        }
    }

}
