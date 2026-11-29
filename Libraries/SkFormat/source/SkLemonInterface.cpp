//=============================================================================
// SkLemonFormula Css  interface width Lemon
//=============================================================================
#include <SkApplication.hpp>
#include "../include/SkLemonFormatInterface.hpp"
#include "../include/SkLemonFormat.hpp"
#include "../include/SkLemonFormat.h"

#include <algorithm>
#include <cctype>
#include <map>

#define _DEBUGSKcompil

namespace SkFormat {

namespace {

tBool IsCssSpace(tChar sChar) {
    return std::isspace(static_cast<unsigned char>(sChar)) != 0;
}

tBool IsCustomIdentChar(tChar sChar) {
    return std::isalnum(static_cast<unsigned char>(sChar)) != 0 || sChar == '_' || sChar == '-';
}

void TrimEnds(tString& sText) {
    tSize wBegin = 0;
    while (wBegin < sText.size() && IsCssSpace(sText[wBegin])) {
        wBegin++;
    }
    tSize wEnd = sText.size();
    while (wEnd > wBegin && IsCssSpace(sText[wEnd - 1])) {
        wEnd--;
    }
    sText = sText.substr(wBegin, wEnd - wBegin);
}

// Copies a /* */ comment or a quoted string, including the delimiters.
tBool CopyCssSkip(const tString& sIn, tSize& sIndex, tString& sOut) {
    if (sIndex >= sIn.size()) {
        return false;
    }
    if (sIn[sIndex] == '/' && sIndex + 1 < sIn.size() && sIn[sIndex + 1] == '*') {
        tSize wEnd = sIndex + 2;
        while (wEnd + 1 < sIn.size() && !(sIn[wEnd] == '*' && sIn[wEnd + 1] == '/')) {
            wEnd++;
        }
        if (wEnd + 1 < sIn.size()) {
            wEnd += 2;
        } else {
            wEnd = sIn.size();
        }
        sOut.append(sIn, sIndex, wEnd - sIndex);
        sIndex = wEnd;
        return true;
    }
    tChar wQuote = sIn[sIndex];
    if (wQuote == '"' || wQuote == '\'') {
        tSize wEnd = sIndex + 1;
        while (wEnd < sIn.size() && sIn[wEnd] != wQuote) {
            if (sIn[wEnd] == '\\' && wEnd + 1 < sIn.size()) {
                wEnd += 2;
            } else {
                wEnd++;
            }
        }
        if (wEnd < sIn.size()) {
            wEnd++;
        }
        sOut.append(sIn, sIndex, wEnd - sIndex);
        sIndex = wEnd;
        return true;
    }
    return false;
}

// One pass. Declarations are removed and stored. var() is left for the next step.
tBool CollectCustomProperties(const tString& sIn, tString& sOut, std::map<tString, tString>& sVars, tString& sError) {
    sOut.clear();
    tInt wParen = 0;
    for (tSize wIndex = 0; wIndex < sIn.size();) {
        if (CopyCssSkip(sIn, wIndex, sOut)) {
            continue;
        }
        if (sIn[wIndex] == '(') {
            wParen++;
            sOut.push_back(sIn[wIndex++]);
            continue;
        }
        if (sIn[wIndex] == ')') {
            if (wParen > 0) {
                wParen--;
            }
            sOut.push_back(sIn[wIndex++]);
            continue;
        }
        tBool wDeclare = wParen == 0 && sIn[wIndex] == '-' && wIndex + 1 < sIn.size() && sIn[wIndex + 1] == '-';
        if (!wDeclare) {
            sOut.push_back(sIn[wIndex++]);
            continue;
        }
        tSize wName = wIndex + 2;
        tSize wNameEnd = wName;
        while (wNameEnd < sIn.size() && IsCustomIdentChar(sIn[wNameEnd])) {
            wNameEnd++;
        }
        tSize wCursor = wNameEnd;
        while (wCursor < sIn.size() && IsCssSpace(sIn[wCursor])) {
            wCursor++;
        }
        if (wNameEnd == wName || wCursor >= sIn.size() || sIn[wCursor] != ':') {
            sOut.push_back(sIn[wIndex++]);
            continue;
        }
        wCursor++;
        tInt wValueParen = 0;
        tSize wValueStart = wCursor;
        while (wCursor < sIn.size()) {
            if (sIn[wCursor] == '"' || sIn[wCursor] == '\'' || (sIn[wCursor] == '/' && wCursor + 1 < sIn.size() && sIn[wCursor + 1] == '*')) {
                tString wSkipped;
                if (!CopyCssSkip(sIn, wCursor, wSkipped)) {
                    break;
                }
                continue;
            }
            if (sIn[wCursor] == '(') {
                wValueParen++;
            } else if (sIn[wCursor] == ')' && wValueParen > 0) {
                wValueParen--;
            } else if (sIn[wCursor] == ';' && wValueParen == 0) {
                break;
            }
            wCursor++;
        }
        if (wCursor >= sIn.size() || sIn[wCursor] != ';') {
            sError = "Unclosed custom property --" + sIn.substr(wName, wNameEnd - wName);
            return false;
        }
        tString wValue = sIn.substr(wValueStart, wCursor - wValueStart);
        TrimEnds(wValue);
        sVars[sIn.substr(wName, wNameEnd - wName)] = wValue;
        wIndex = wCursor + 1;
    }
    return true;
}

// Replaces one level of var(--name) and var(--name, fallback). Skips comments and strings.
tBool SubstituteVarsOnce(const tString& sIn, const std::map<tString, tString>& sVars, tString& sOut, tBool& sChanged, tString& sError) {
    sOut.clear();
    sChanged = false;
    for (tSize wIndex = 0; wIndex < sIn.size();) {
        if (CopyCssSkip(sIn, wIndex, sOut)) {
            continue;
        }
        tBool wCall = wIndex + 3 <= sIn.size() && sIn.compare(wIndex, 3, "var") == 0
            && (wIndex == 0 || !IsCustomIdentChar(sIn[wIndex - 1]));
        tSize wArgs = wIndex + 3;
        if (wCall) {
            while (wArgs < sIn.size() && IsCssSpace(sIn[wArgs])) {
                wArgs++;
            }
            wCall = wArgs < sIn.size() && sIn[wArgs] == '(';
        }
        if (!wCall) {
            sOut.push_back(sIn[wIndex++]);
            continue;
        }
        tSize wCursor = wArgs + 1;
        while (wCursor < sIn.size() && IsCssSpace(sIn[wCursor])) {
            wCursor++;
        }
        if (wCursor + 1 >= sIn.size() || sIn[wCursor] != '-' || sIn[wCursor + 1] != '-') {
            sError = "var() expects a custom property name";
            return false;
        }
        tSize wName = wCursor + 2;
        tSize wNameEnd = wName;
        while (wNameEnd < sIn.size() && IsCustomIdentChar(sIn[wNameEnd])) {
            wNameEnd++;
        }
        wCursor = wNameEnd;
        while (wCursor < sIn.size() && IsCssSpace(sIn[wCursor])) {
            wCursor++;
        }
        tString wFallback;
        tBool wHasFallback = false;
        if (wCursor < sIn.size() && sIn[wCursor] == ',') {
            wHasFallback = true;
            wCursor++;
            tSize wFallbackStart = wCursor;
            tInt wDepth = 1;
            while (wCursor < sIn.size() && wDepth > 0) {
                if (sIn[wCursor] == '"' || sIn[wCursor] == '\'' || (sIn[wCursor] == '/' && wCursor + 1 < sIn.size() && sIn[wCursor + 1] == '*')) {
                    tString wSkipped;
                    CopyCssSkip(sIn, wCursor, wSkipped);
                    continue;
                }
                if (sIn[wCursor] == '(') {
                    wDepth++;
                } else if (sIn[wCursor] == ')') {
                    wDepth--;
                    if (wDepth == 0) {
                        break;
                    }
                }
                wCursor++;
            }
            wFallback = sIn.substr(wFallbackStart, wCursor - wFallbackStart);
            TrimEnds(wFallback);
        }
        if (wCursor >= sIn.size() || sIn[wCursor] != ')') {
            sError = "Unclosed var() in CSS";
            return false;
        }
        tString wNameText = sIn.substr(wName, wNameEnd - wName);
        std::map<tString, tString>::const_iterator wFound = sVars.find(wNameText);
        if (wFound != sVars.end()) {
            sOut += wFound->second;
        } else if (wHasFallback) {
            sOut += wFallback;
        } else {
            sError = "CSS custom property is not defined: --" + wNameText;
            return false;
        }
        sChanged = true;
        wIndex = wCursor + 1;
    }
    return true;
}

tBool ResolveVars(tString& sText, std::map<tString, tString>& sVars, tString& sError) {
    tSize wLimit = sVars.size() + 1;
    for (tSize wPass = 0; wPass < wLimit; wPass++) {
        tBool wAny = false;
        for (std::map<tString, tString>::iterator wVar = sVars.begin(); wVar != sVars.end(); ++wVar) {
            tString wNext;
            tBool wChanged = false;
            if (!SubstituteVarsOnce(wVar->second, sVars, wNext, wChanged, sError)) {
                return false;
            }
            if (wChanged) {
                wVar->second = wNext;
                wAny = true;
            }
        }
        tString wNext;
        tBool wChanged = false;
        if (!SubstituteVarsOnce(sText, sVars, wNext, wChanged, sError)) {
            return false;
        }
        if (wChanged) {
            sText = wNext;
            wAny = true;
        }
        if (!wAny) {
            return true;
        }
    }
    sError = "CSS custom property cycle";
    return false;
}

// :root is not a selector here. A block that only held custom properties is dropped.
void DropEmptyPseudoRules(tString& sText) {
    tString wOut;
    for (tSize wIndex = 0; wIndex < sText.size();) {
        if (CopyCssSkip(sText, wIndex, wOut)) {
            continue;
        }
        if (sText[wIndex] != '{') {
            wOut.push_back(sText[wIndex++]);
            continue;
        }
        tSize wBody = wIndex + 1;
        tInt wDepth = 1;
        tBool wEmpty = true;
        while (wBody < sText.size() && wDepth > 0) {
            if (sText[wBody] == '/' && wBody + 1 < sText.size() && sText[wBody + 1] == '*') {
                tString wSkipped;
                CopyCssSkip(sText, wBody, wSkipped);
                continue;
            }
            if (sText[wBody] == '"' || sText[wBody] == '\'') {
                tString wSkipped;
                CopyCssSkip(sText, wBody, wSkipped);
                wEmpty = false;
                continue;
            }
            if (sText[wBody] == '{') {
                wDepth++;
            } else if (sText[wBody] == '}') {
                wDepth--;
                if (wDepth == 0) {
                    break;
                }
            } else if (!IsCssSpace(sText[wBody])) {
                wEmpty = false;
            }
            wBody++;
        }
        tSize wSelector = wOut.size();
        while (wSelector > 0 && IsCssSpace(wOut[wSelector - 1])) {
            wSelector--;
        }
        while (wSelector > 0 && wOut[wSelector - 1] != '}') {
            wSelector--;
        }
        tString wName = wOut.substr(wSelector, wOut.size() - wSelector);
        tString wBare;
        for (tSize wChar = 0; wChar < wName.size();) {
            tString wIgnored;
            if (wChar + 1 < wName.size() && wName[wChar] == '/' && wName[wChar + 1] == '*') {
                CopyCssSkip(wName, wChar, wIgnored);
                continue;
            }
            wBare.push_back(wName[wChar++]);
        }
        TrimEnds(wBare);
        if (wEmpty && !wBare.empty() && wBare[0] == ':') {
            wOut.resize(wSelector);
            wIndex = (wBody < sText.size()) ? wBody + 1 : sText.size();
            continue;
        }
        wOut.push_back(sText[wIndex++]);
    }
    sText.swap(wOut);
}

// Global custom properties. Collected in source order, then var() is replaced
// before Lemon sees the sheet. A later --name replaces an earlier one.
tBool ExpandCustomProperties(const tString& sIn, tString& sOut, tString& sError) {
    std::map<tString, tString> wVars;
    if (!CollectCustomProperties(sIn, sOut, wVars, sError)) {
        return false;
    }
    if (wVars.empty()) {
        return true;
    }
    if (!ResolveVars(sOut, wVars, sError)) {
        return false;
    }
    DropEmptyPseudoRules(sOut);
    return true;
}

// Lowercase ASCII lexeme for resolving CSS keywords when tKind was not set on the token.
tString LexemeLowerAscii(tLexerToken* sToken) {
    tString wLower = sToken->Lexeme();
    std::transform(wLower.begin(), wLower.end(), wLower.begin(),
                   [](unsigned char c) { return static_cast<tChar>(std::tolower(c)); });
    return wLower;
}

} // namespace

    // Class interface with Lemon ================================================
    tLemonFormatInterface::tLemonFormatInterface() : tClass(),
                m_FormatCss(nullptr),
                m_LemonReserved(),
                m_LemonParser(nullptr),
                m_Code(""),
                m_CompilError(false),
                m_Error(""),
                m_ErrorLine(0),
                m_ErrorColumn(0),
                m_Width(),
                m_Height(),
                m_MinWidth(),
                m_MaxWidth(),
                m_MinHeight(),
                m_MaxHeight(),
                m_Padding(),
                m_IsPadding(false),
                m_Margin(),
                m_IsMargin(false),
                m_FontCss(),
                m_IsFont(false),
                m_BorderRectCss(),
                m_IsBorder(false),
                m_ShadowCss(),
                m_IsShadow(false),
                m_TextCss(),
                m_IsText(),
                m_IsCellAlloc(false),
                m_CellAlloc(0) {
                m_FormatRoot = SkFormat::tFormatRoot::Instance();
    }

    void tLemonFormatInterface::Clear() {
        m_CompilError=false;
        m_Error="";
        m_ErrorLine=0;
        m_ErrorColumn=0;
        m_CellAlloc=0;
        ClearRule();
    }

    void tLemonFormatInterface::ClearRule() {
        // EndCss writes whatever is still set. A new selector must start empty,
        // otherwise min/max/padding from the previous rule land on this one.
        m_Width.Unit(tUnitMetrics::none);
        m_Height.Unit(tUnitMetrics::none);
        m_MinWidth.Unit(tUnitMetrics::none);
        m_MaxWidth.Unit(tUnitMetrics::none);
        m_MinHeight.Unit(tUnitMetrics::none);
        m_MaxHeight.Unit(tUnitMetrics::none);
        m_GridTracks.clear();
        m_FlexBasis.Unit(tUnitMetrics::none);
        m_Padding.Clear();
        m_IsPadding=false;
        m_Margin.Clear();
        m_IsMargin=false;
        m_FontCss.Clear();
        m_IsFont=false;
        m_BorderRectCss.Clear();
        m_IsBorder=false;
        m_ShadowCss.Clear();
        m_IsShadow=false;
        m_TextCss.Clear();
        m_IsText=false;
        m_VectorUnitCss.clear();
        m_IsCellAlloc=false;
        m_CellAlloc = 0;
    }

    tString tLemonFormatInterface::CustomPropertiesBlock(const tChar* sCss) {
        std::map<tString, tString> wVars;
        tString wRest;
        tString wError;
        if (!CollectCustomProperties(sCss, wRest, wVars, wError) || wVars.empty()) {
            return tString();
        }
        // Raw values: a value that uses var() is resolved with the text that gets this block.
        tString wBlock = ":root{";
        for (const auto& wVar : wVars) {
            wBlock += "--" + wVar.first + ":" + wVar.second + ";";
        }
        return wBlock + "}";
    }

    tBool tLemonFormatInterface::Compil(const tChar* sCode) {
#ifdef debugcompil
        cout << "Compil "  << sCode << endl;
#endif
        // Custom properties are text-replaced. Lemon only sees ordinary values.
        tString wExpanded;
        tString wExpandError;
        if (!ExpandCustomProperties(sCode, wExpanded, wExpandError)) {
            m_CompilError = true;
            m_Error = wExpandError;
            m_ErrorLine = 0;
            m_ErrorColumn = 0;
            std::cerr << wExpandError << std::endl;
            return false;
        }
        // Init each time for reset system (problem with synatx error)
        ParserInit(this);
        m_Code = wExpanded;
        // Compilation with Lemon =====================================
        ParserRun(this, m_Code.c_str());
        // Free parser
        ParserDone(this);
        
        if (CompilError()) {
           // not Ok
            cerr << ErrorWithDetail() << endl;
        }
         return(!CompilError());
    }

    tFormatRef tLemonFormatInterface::CellAlloc() { return (m_CellAlloc); }

    // Reference =================================================================
    tBool tLemonFormatInterface::AddIdRef(tString sName, tInt sId, tVirtualClass* sClass,tKind sKind) {
        return(m_LemonReserved.AddIdRef(sName, sId, sClass,sKind));
    }

    tInt tLemonFormatInterface::Id(tString sName) {
        return(m_LemonReserved.Id(sName));
    }

    tLemonFormatIdRef& tLemonFormatInterface::IdRef(tString sName) {
        return(m_LemonReserved.IdRef(sName));
    }
    
   
    // Interface formula stack ================================================
    void tLemonFormatInterface::BeginCss(tLexerToken* sName,tLexerToken* sSpeudo) {
        ClearRule();
        tString wName="";
        switch (sName->Kind()) {
            case tKind::Css:  break;
            case tKind::CssClass: wName+= "."; break;
            case tKind::CssId: wName+="#"; break;
            default:
                break;
        }
        wName+=sName->Lexeme();
        if (sSpeudo!=nullptr) {
            switch (sSpeudo->Kind()) {
                case tKind::Hover : wName+= ":hover"; break;
                case tKind::Focus : wName+= ":focus"; break;
                case tKind::Active : wName+= ":active"; break;
                case tKind::Disabled : wName+= ":disabled"; break;
                case tKind::Enabled : wName+= ":enabled"; break;
                default:
                    break;
            }
        }
        // Is Cell
        if (wName=="ApplyCell") {
            m_IsCellAlloc=true;
            m_FormatRoot->AllocFormatRef();
        } else {
            m_IsCellAlloc=false;
            // Alloc Format
            m_FormatCss=m_FormatRoot->AllocFormat(wName);
        }
    }


    void tLemonFormatInterface::EndCss() {
        if (m_Width.Unit()!=tUnitMetrics::none) {
            m_FormatRoot->Width(m_Width);
        }
        if (m_Height.Unit()!=tUnitMetrics::none) {
            m_FormatRoot->Height(m_Height);
        }
        if (m_MinWidth.Unit()!=tUnitMetrics::none) {
            m_FormatRoot->MinWidth(m_MinWidth);
        }
        if (m_MaxWidth.Unit()!=tUnitMetrics::none) {
            m_FormatRoot->MaxWidth(m_MaxWidth);
        }
        if (m_MinHeight.Unit()!=tUnitMetrics::none) {
            m_FormatRoot->MinHeight(m_MinHeight);
        }
        if (m_MaxHeight.Unit()!=tUnitMetrics::none) {
            m_FormatRoot->MaxHeight(m_MaxHeight);
        }
        if (m_IsPadding) {
            m_FormatRoot->Padding(m_Padding);
        }
        if (m_IsMargin) {
            m_FormatRoot->Margin(m_Margin);
        }
        if (m_IsBorder) {
            m_FormatRoot->BorderRect(m_BorderRectCss);
        }
        if (m_IsShadow) {
            m_FormatRoot->Shadow(m_ShadowCss);
        }
        if (m_IsFont) {
            m_FormatRoot->Font(m_FontCss);
        }
        if (m_IsText) {
            m_FormatRoot->Text(m_TextCss);
        }
        if (m_IsCellAlloc) {
            m_CellAlloc=m_FormatRoot->ApplyCell();
        } else {
            m_FormatRoot->Validate();
        }
    }

    void tLemonFormatInterface::BeginKind(tLexerToken* sToken) {
    
        /*
        switch (sToken->Kind()) {
            case tKind::Width: cout << "Width" << endl; break;
            case tKind::Height: cout << "Height" << endl; break;
            case tKind::Color: cout << "Color" << endl; break;
            case tKind::BackgroundColor: cout << "Backgroundcolor" << endl; break;
            
            case tKind::Padding: cout << "Padding" << endl; break;
            case tKind::Padding_left: cout << "Padding-left" << endl; break;
            case tKind::Padding_top: cout << "Padding-top" << endl; break;
            case tKind::Padding_right: cout << "Padding-right" << endl; break;
            case tKind::Padding_bottom: cout << "Padding-bottom" << endl; break;
            
            case tKind::Margin: cout << "Margin" << endl; break;
            case tKind::Margin_left: cout << "Margin-left" << endl; break;
            case tKind::Margin_top: cout << "Margin-top" << endl; break;
            case tKind::Margin_right: cout << "Margin-right" << endl; break;
            case tKind::Margin_bottom: cout << "Margin-bottom" << endl; break;
            
            case tKind::Font: cout << "Font" << endl; break;
            
            case tKind::Border: cout << "Border" << endl; break;
            case tKind::Border_left: cout << "Border-left" << endl; break;
            case tKind::Border_top: cout << "Border-top" << endl; break;
            case tKind::Border_right: cout << "Border-right" << endl; break;
            case tKind::Border_bottom: cout << "Border-bottom" << endl; break;
            case tKind::Border_radius: cout << "Border-radius" << endl; break;
            case tKind::Border_top_left_radius: cout << "Border-top-left-radius" << endl; break;
            case tKind::Border_top_right_radius: cout << "Border-top-right-radius" << endl; break;
            case tKind::Border_bottom_left_radius: cout << "Border-bottom-left-radius" << endl; break;
            case tKind::Border_bottom_right_radius: cout << "Border-bottom-right-radius" << endl; break;
            default:
                break;
        }
        */
        // Push Last Token
        m_StackKind.push(sToken->Kind());
        // A second box-shadow in the same rule replaces the first one.
        if (sToken->Kind() == tKind::BoxShadow) {
            m_ShadowCss.Clear();
            m_IsShadow = false;
        }
    }

    
    void tLemonFormatInterface::EndKind() {
        if (m_VectorUnitCss.size()>0) {
            // Treat multiple size like paddin 10px 20px 20px 40px
            tKind wLastElem=m_StackKind.top();
            switch (wLastElem) {
                case tKind::Padding: {
                    m_Padding.ApplyUnit(&m_VectorUnitCss);
                    break;
                }
                case tKind::Margin:  {
                    m_Margin.ApplyUnit(&m_VectorUnitCss);
                    break;
                }
                case tKind::Border: {
                    m_BorderRectCss.ApplyUnit(&m_VectorUnitCss);
                    break;
                }
                case tKind::Border_radius:  {
                    m_BorderRectCss.ApplyRadiusUnit(&m_VectorUnitCss);
                    break;
                }
                case tKind::BoxShadow: {
                    // Two lengths are required (offset-x and offset-y).
                    if (m_VectorUnitCss.size() >= 2) {
                        m_ShadowCss.ApplyUnits(&m_VectorUnitCss);
                        m_IsShadow = true;
                    }
                    break;
                }
                case tKind::Gap: {
                    m_FormatRoot->LayoutCss().RowGap(m_VectorUnitCss[0]);
                    m_FormatRoot->LayoutCss().ColumnGap(m_VectorUnitCss[m_VectorUnitCss.size() > 1 ? 1 : 0]);
                    break;
                }
                default:
                    break;
            }
        }
        m_VectorUnitCss.clear();
        if (!m_StackKind.empty()) {
            switch (m_StackKind.top()) {
                case tKind::Grid_template_columns: m_FormatRoot->LayoutCss().GridTemplateColumns(m_GridTracks); m_GridTracks.clear(); break;
                case tKind::Grid_template_rows: m_FormatRoot->LayoutCss().GridTemplateRows(m_GridTracks); m_GridTracks.clear(); break;
                case tKind::Grid_column: m_FormatRoot->LayoutCss().GridColumn(m_GridTracks); m_GridTracks.clear(); break;
                case tKind::Grid_row: m_FormatRoot->LayoutCss().GridRow(m_GridTracks); m_GridTracks.clear(); break;
                default: break;
            }
        }
        m_StackKind.pop();
    }

    void tLemonFormatInterface::SizeAuto() {
        if (m_StackKind.empty()) return;
        // A written auto is kept as a real value (not none). EndCss stores it and the cascade
        // lets it override an earlier length. Layout treats it like an unset length.
        tUnitCss wAuto = tUnitCss::Auto();
        switch (m_StackKind.top()) {
            case tKind::Width: m_Width = wAuto; break;
            case tKind::Height: m_Height = wAuto; break;
            case tKind::MinWidth: m_MinWidth = wAuto; break;
            case tKind::MaxWidth: m_MaxWidth = wAuto; break;
            case tKind::MinHeight: m_MinHeight = wAuto; break;
            case tKind::MaxHeight: m_MaxHeight = wAuto; break;
            case tKind::Left: m_FormatRoot->LayoutCss().Left(wAuto); break;
            case tKind::Top: m_FormatRoot->LayoutCss().Top(wAuto); break;
            case tKind::Right: m_FormatRoot->LayoutCss().Right(wAuto); break;
            case tKind::Bottom: m_FormatRoot->LayoutCss().Bottom(wAuto); break;
            case tKind::Flex_basis: m_FormatRoot->LayoutCss().FlexBasis(wAuto); break;
            default: break;
        }
    }

    const tRecColor* tLemonFormatInterface::Color(tString sName) {
        return(m_LemonReserved.Color(sName));
    }

    void tLemonFormatInterface::ColorStr(tLexerToken* sToken) {
        tKind wLastElem=m_StackKind.top();
        switch (wLastElem) {
            case tKind::Color: m_FormatRoot->Color().ColorName(sToken->Lexeme());  break;
            case tKind::BackgroundColor: m_FormatRoot->BackgroundColor().ColorName(sToken->Lexeme());  break;
            case tKind::AccentColor: m_FormatRoot->AccentColor().ColorName(sToken->Lexeme());  break;
            case tKind::AccentOff: m_FormatRoot->AccentOff().ColorName(sToken->Lexeme());  break;
            case tKind::Border:  m_BorderRectCss.All().Color().ColorName(sToken->Lexeme()); break;
            case tKind::Border_left: m_BorderRectCss.Left().Color().ColorName(sToken->Lexeme()); break;
            case tKind::Border_top: m_BorderRectCss.Top().Color().ColorName(sToken->Lexeme()); break;
            case tKind::Border_right: m_BorderRectCss.Right().Color().ColorName(sToken->Lexeme()); break;
            case tKind::Border_bottom: m_BorderRectCss.Bottom().Color().ColorName(sToken->Lexeme()); break;
            case tKind::BoxShadow: m_ShadowCss.Color().ColorName(sToken->Lexeme()); break;
            default:
                break;
        }
    }

    void tLemonFormatInterface::ColorHash(tLexerToken* sToken) {
        tKind wLastElem=m_StackKind.top();
        tString wColorHex=sToken->Lexeme();
        wColorHex.erase(0,1);
        
        switch (wLastElem) {
            case tKind::Color: m_FormatRoot->Color().ColorHex(wColorHex);  break;
            case tKind::BackgroundColor: m_FormatRoot->BackgroundColor().ColorHex(wColorHex);  break;
            case tKind::AccentColor: m_FormatRoot->AccentColor().ColorHex(wColorHex);  break;
            case tKind::AccentOff: m_FormatRoot->AccentOff().ColorHex(wColorHex);  break;
            case tKind::Border:  m_BorderRectCss.All().Color().ColorHex(wColorHex); break;
            case tKind::Border_left: m_BorderRectCss.Left().Color().ColorHex(wColorHex); break;
            case tKind::Border_top: m_BorderRectCss.Top().Color().ColorHex(wColorHex); break;
            case tKind::Border_right: m_BorderRectCss.Right().Color().ColorHex(wColorHex); break;
            case tKind::Border_bottom: m_BorderRectCss.Bottom().Color().ColorHex(wColorHex); break;
            case tKind::BoxShadow: m_ShadowCss.Color().ColorHex(wColorHex); break;
            default:
                break;
        }
    }

    void tLemonFormatInterface::ColorRgb(tLexerToken* sR,tLexerToken* sG,tLexerToken* sB) {
        tKind wLastElem=m_StackKind.top();
        tUByte wRed=tUByte(atoi(sR->Lexeme().c_str()));
        tUByte wGreen=tUByte(atoi(sG->Lexeme().c_str()));
        tUByte wBlue=tUByte(atoi(sB->Lexeme().c_str()));
        switch (wLastElem) {
            case tKind::Color: m_FormatRoot->Color().ColorRgb(wRed, wGreen, wBlue);  break;
            case tKind::BackgroundColor: m_FormatRoot->BackgroundColor().ColorRgb(wRed, wGreen, wBlue); break;
            case tKind::AccentColor: m_FormatRoot->AccentColor().ColorRgb(wRed, wGreen, wBlue); break;
            case tKind::AccentOff: m_FormatRoot->AccentOff().ColorRgb(wRed, wGreen, wBlue); break;
            case tKind::Border:  m_BorderRectCss.All().Color().ColorRgb(wRed, wGreen, wBlue); break;
            case tKind::Border_left: m_BorderRectCss.Left().Color().ColorRgb(wRed, wGreen, wBlue);   break;
            case tKind::Border_top: m_BorderRectCss.Top().Color().ColorRgb(wRed, wGreen, wBlue);  break;
            case tKind::Border_right: m_BorderRectCss.Right().Color().ColorRgb(wRed, wGreen, wBlue);  break;
            case tKind::Border_bottom: m_BorderRectCss.Bottom().Color().ColorRgb(wRed, wGreen, wBlue);  break;
            case tKind::BoxShadow: m_ShadowCss.Color().ColorRgb(wRed, wGreen, wBlue); break;
            default:
                break;
        }
    }

    void tLemonFormatInterface::ColorRgba(tLexerToken* sR,tLexerToken* sG,tLexerToken* sB,tLexerToken* sA) {
        tKind wLastElem=m_StackKind.top();
        tUByte wRed=tUByte(atoi(sR->Lexeme().c_str()));
        tUByte wGreen=tUByte(atoi(sG->Lexeme().c_str()));
        tUByte wBlue=tUByte(atoi(sB->Lexeme().c_str()));
        // Integer alpha is 0..255. Float alpha is 0..1.
        tFloat wOpacity = 1;
        if (sA->Kind() == tKind::Float) {
            wOpacity = tFloat(atof(sA->Lexeme().c_str()));
        } else {
            wOpacity = tFloat(atoi(sA->Lexeme().c_str())) / tFloat(255);
        }
        if (wOpacity < 0) wOpacity = 0;
        if (wOpacity > 1) wOpacity = 1;
   
        switch (wLastElem) {
            case tKind::Color:  {
                m_FormatRoot->Color().ColorRgb(wRed, wGreen, wBlue);
                m_FormatRoot->Color().Opacity(wOpacity);
                break;
            }
            case tKind::BackgroundColor: {
                m_FormatRoot->BackgroundColor().ColorRgb(wRed, wGreen, wBlue);
                m_FormatRoot->BackgroundColor().Opacity(wOpacity);
                break;
            }
            case tKind::AccentColor: {
                m_FormatRoot->AccentColor().ColorRgb(wRed, wGreen, wBlue);
                m_FormatRoot->AccentColor().Opacity(wOpacity);
                break;
            }
            case tKind::AccentOff: {
                m_FormatRoot->AccentOff().ColorRgb(wRed, wGreen, wBlue);
                m_FormatRoot->AccentOff().Opacity(wOpacity);
                break;
            }
            case tKind::Border: {
                m_BorderRectCss.All().Color().ColorRgb(wRed, wGreen, wBlue);
                m_BorderRectCss.All().Color().Opacity(wOpacity);
                break;
            }
            case tKind::Border_left: {
                m_BorderRectCss.Left().Color().ColorRgb(wRed, wGreen, wBlue);
                m_BorderRectCss.Left().Color().Opacity(wOpacity);
                break;
            }
            case tKind::Border_top: {
                m_BorderRectCss.Top().Color().ColorRgb(wRed, wGreen, wBlue);
                m_BorderRectCss.Top().Color().Opacity(wOpacity);
                break;
            }
            case tKind::Border_right: {
                m_BorderRectCss.Right().Color().ColorRgb(wRed, wGreen, wBlue);
                m_BorderRectCss.Right().Color().Opacity(wOpacity);
                break;
            }
            case tKind::Border_bottom: {
                m_BorderRectCss.Bottom().Color().ColorRgb(wRed, wGreen, wBlue);
                m_BorderRectCss.Bottom().Color().Opacity(wOpacity);
                break;
            }
            case tKind::BoxShadow: {
                m_ShadowCss.Color().ColorRgb(wRed, wGreen, wBlue);
                m_ShadowCss.Color().Opacity(wOpacity);
                break;
            }
            default:
                break;
        }
    }

    void tLemonFormatInterface::ShadowInset() {
        m_ShadowCss.Inset(true);
    }

    void tLemonFormatInterface::Opacity(tLexerToken* sToken) {
        tFloat wOpacity=tFloat(atof(sToken->Lexeme().c_str()));
        m_FormatRoot->BackgroundColor().Opacity(wOpacity);
    }

    void tLemonFormatInterface::Cursor(tLexerToken* sToken) {
        tCursorCss wCursor = CursorCssFromName(sToken->Lexeme());
        if (wCursor == tCursorCss::NotSet) {
            CompilError(true);
            Error("Unknown cursor " + sToken->Lexeme(), 0, 0);
            return;
        }
        m_FormatRoot->CursorCss(wCursor);
    }

    void tLemonFormatInterface::ZIndex(tLexerToken* sToken) {
        m_FormatRoot->ZIndex(tInt(atoi(sToken->Lexeme().c_str())));
    }

    void tLemonFormatInterface::ZIndexAuto() {
        m_FormatRoot->ZIndexAuto();
    }

    // Layout =================================================================
    namespace {
        // A browser drops a declaration it does not know and keeps the rest of the rule.
        // The compile stays valid; the message only tells the author what was dropped.
        void IgnoreValue(const tChar* sProperty, tLexerToken* sToken) {
            cerr << "Ignored " << sProperty << ": " << sToken->Lexeme() << endl;
        }
    }

    void tLemonFormatInterface::Display(tLexerToken* sToken) {
        tDisplayCss wValue = DisplayCssFromName(sToken->Lexeme());
        if (wValue == tDisplayCss::NotSet) {
            IgnoreValue("display", sToken);
            return;
        }
        m_FormatRoot->LayoutCss().Display(wValue);
    }

    void tLemonFormatInterface::Position(tLexerToken* sToken) {
        tPositionCss wValue = PositionCssFromName(sToken->Lexeme());
        if (wValue == tPositionCss::NotSet) {
            IgnoreValue("position", sToken);
            return;
        }
        m_FormatRoot->LayoutCss().Position(wValue);
    }

    void tLemonFormatInterface::FlexDirection(tLexerToken* sToken) {
        tFlexDirectionCss wValue = FlexDirectionCssFromName(sToken->Lexeme());
        if (wValue == tFlexDirectionCss::NotSet) {
            IgnoreValue("flex-direction", sToken);
            return;
        }
        m_FormatRoot->LayoutCss().FlexDirection(wValue);
    }

    void tLemonFormatInterface::FlexWrap(tLexerToken* sToken) {
        tFlexWrapCss wValue = FlexWrapCssFromName(sToken->Lexeme());
        if (wValue == tFlexWrapCss::NotSet) {
            IgnoreValue("flex-wrap", sToken);
            return;
        }
        m_FormatRoot->LayoutCss().FlexWrap(wValue);
    }

    void tLemonFormatInterface::JustifyContent(tLexerToken* sToken) {
        tJustifyCss wValue = JustifyCssFromName(sToken->Lexeme());
        if (wValue == tJustifyCss::NotSet) {
            IgnoreValue("justify-content", sToken);
            return;
        }
        m_FormatRoot->LayoutCss().JustifyContent(wValue);
    }

    void tLemonFormatInterface::AlignItems(tLexerToken* sToken) {
        tAlignCss wValue = AlignCssFromName(sToken->Lexeme());
        if (wValue == tAlignCss::NotSet) {
            IgnoreValue("align-items", sToken);
            return;
        }
        m_FormatRoot->LayoutCss().AlignItems(wValue);
    }

    void tLemonFormatInterface::JustifyItems(tLexerToken* sToken) {
        tAlignCss wValue = AlignCssFromName(sToken->Lexeme());
        if (wValue == tAlignCss::NotSet) {
            IgnoreValue("justify-items", sToken);
            return;
        }
        m_FormatRoot->LayoutCss().JustifyItems(wValue);
    }

    void tLemonFormatInterface::AlignContent(tLexerToken* sToken) {
        tAlignCss wValue = AlignCssFromName(sToken->Lexeme());
        if (wValue == tAlignCss::NotSet) {
            IgnoreValue("align-content", sToken);
            return;
        }
        m_FormatRoot->LayoutCss().AlignContent(wValue);
    }

    // Flex item ==============================================================
    void tLemonFormatInterface::FlexGrow(tLexerToken* sToken) {
        tFloat wValue = tFloat(atof(sToken->Lexeme().c_str()));
        if (wValue < 0) {
            IgnoreValue("flex-grow", sToken);
            return;
        }
        m_FormatRoot->LayoutCss().FlexGrow(wValue);
    }

    void tLemonFormatInterface::FlexShrink(tLexerToken* sToken) {
        tFloat wValue = tFloat(atof(sToken->Lexeme().c_str()));
        if (wValue < 0) {
            IgnoreValue("flex-shrink", sToken);
            return;
        }
        m_FormatRoot->LayoutCss().FlexShrink(wValue);
    }

    void tLemonFormatInterface::FlexKeyword(tFloat sGrow, tFloat sShrink) {
        tLayoutCss& wLayout = m_FormatRoot->LayoutCss();
        wLayout.FlexGrow(sGrow);
        wLayout.FlexShrink(sShrink);
        wLayout.FlexBasis(tUnitCss::Auto());
    }

    void tLemonFormatInterface::FlexFactors(tLexerToken* sGrow, tLexerToken* sShrink) {
        tLayoutCss& wLayout = m_FormatRoot->LayoutCss();
        wLayout.FlexGrow((sGrow != nullptr) ? tFloat(atof(sGrow->Lexeme().c_str())) : 1);
        wLayout.FlexShrink((sShrink != nullptr) ? tFloat(atof(sShrink->Lexeme().c_str())) : 1);
        // flex: 1 means a basis of 0, not auto: the item shares the whole line.
        wLayout.FlexBasis(m_FlexBasis.IsNone() ? tUnitCss(0, tUnitMetrics::pixels) : m_FlexBasis);
        m_FlexBasis.Unit(tUnitMetrics::none);
    }

    void tLemonFormatInterface::FlexBasisAuto() {
        m_FormatRoot->LayoutCss().FlexBasis(tUnitCss::Auto());
    }

    void tLemonFormatInterface::FlexBasisNumber(tLexerToken* sToken) {
        // CSS only accepts a bare 0 as a length.
        if (atof(sToken->Lexeme().c_str()) != 0) {
            IgnoreValue("flex", sToken);
            return;
        }
        m_FormatRoot->LayoutCss().FlexBasis(tUnitCss(0, tUnitMetrics::pixels));
    }

    void tLemonFormatInterface::TrackText(const tString& sText) {
        if (!m_GridTracks.empty() && m_GridTracks.back() != '(' && m_GridTracks.back() != ',') {
            m_GridTracks += " ";
        }
        m_GridTracks += sText;
    }

    void tLemonFormatInterface::TrackFr(tLexerToken* sValue, tLexerToken* sUnit) {
        if (sUnit->Lexeme() != "fr") {
            CompilError(true);
            Error("Unknown track unit " + sUnit->Lexeme(), 0, 0);
            return;
        }
        TrackText(sValue->Lexeme() + "fr");
    }

    void tLemonFormatInterface::TrackWord(tLexerToken* sToken) {
        TrackText(sToken->Lexeme());
    }

    void tLemonFormatInterface::TrackFunctionBegin(tLexerToken* sName) {
        tString wName = sName->Lexeme();
        if ((wName != "repeat") && (wName != "minmax")) {
            CompilError(true);
            Error("Unknown track function " + wName, 0, 0);
            return;
        }
        TrackText(wName + "(");
    }

    void tLemonFormatInterface::TrackComma() {
        m_GridTracks += ",";
    }

    void tLemonFormatInterface::TrackFunctionEnd() {
        m_GridTracks += ")";
    }

    void tLemonFormatInterface::GridSpan(tLexerToken* sWord, tLexerToken* sCount) {
        if (sWord->Lexeme() != "span") {
            CompilError(true);
            Error("Unknown grid line " + sWord->Lexeme(), 0, 0);
            return;
        }
        TrackText("span " + sCount->Lexeme());
    }

    void tLemonFormatInterface::FontName(tLexerToken* sName) {
        m_FontCss.Name(sName->Lexeme());
        m_IsFont=true;
    }

    void tLemonFormatInterface::FontFamily(tLexerToken* sFamily) {
        tFontFamily wFontFamily=tFontFamily::none;
        switch (sFamily->Kind()) {
            case tKind::Serif: wFontFamily=tFontFamily::serif; break;
            case tKind::Sans_serif: wFontFamily=tFontFamily::sans_serif; break;
            case tKind::Monospace: wFontFamily=tFontFamily::monospace; break;
            case tKind::Cursive: wFontFamily=tFontFamily::cursive; break;
            case tKind::Fantasy: wFontFamily=tFontFamily::fantasy; break;
            case tKind::System_ui: wFontFamily=tFontFamily::system_ui; break;
            case tKind::Emoji: wFontFamily=tFontFamily::emoji; break;
            case tKind::Math: wFontFamily=tFontFamily::math; break;
            case tKind::Fangsong: wFontFamily=tFontFamily::fangsong; break;
            default:
                break;
        }
        m_FontCss.Family(wFontFamily);
    }

    void tLemonFormatInterface::FontStyle(tLexerToken* sToken) {
        // Do not default to Style(none): an unrecognized Kind would wipe a prior shorthand value.
        tFontStyle wFontStyle = tFontStyle::notuse;
        switch (sToken->Kind()) {
            case tKind::None: wFontStyle=tFontStyle::none; break;
            case tKind::Normal: wFontStyle=tFontStyle::normal;  break;
            case tKind::Oblique: wFontStyle=tFontStyle::oblique; break;
            case tKind::Italic: wFontStyle=tFontStyle::italic; break;
            case tKind::Integer:
            case tKind::Float: {
                wFontStyle=tFontStyle::deg;
                tFloat wFloat=tFloat(atof(sToken->Lexeme().c_str()));
                m_FontCss.ObliqueDegrees(wFloat);
                break;
            }
            default:
                break;
        }
        if (wFontStyle == tFontStyle::notuse) {
            const tString wLower = LexemeLowerAscii(sToken);
            if (wLower == "italic") wFontStyle = tFontStyle::italic;
            else if (wLower == "oblique") wFontStyle = tFontStyle::oblique;
            else if (wLower == "normal") wFontStyle = tFontStyle::normal;
            else if (wLower == "none") wFontStyle = tFontStyle::none;
        }
        if (wFontStyle == tFontStyle::notuse)
            return;
        m_FontCss.Style(wFontStyle);
        m_IsFont=true;

    }

    void tLemonFormatInterface::FontWeight(tLexerToken* sToken) {
        tFontWeight wFontWeight = tFontWeight::notuse;
        tInt wWeightInt=0;
        switch (sToken->Kind()) {
            case tKind::None: wFontWeight=tFontWeight::none; break;
            case tKind::Normal: wFontWeight=tFontWeight::normal; break;
            case tKind::Bold: wFontWeight=tFontWeight::bold; break;
            case tKind::Lighter: wFontWeight=tFontWeight::lighter;   break;
            case tKind::Bolder: wFontWeight=tFontWeight::bolder; break;
            case tKind::Integer: {
                wFontWeight=tFontWeight::integer;
                wWeightInt=atoi(sToken->Lexeme().c_str());
                break;
            }
            case tKind::Float: {
                wFontWeight=tFontWeight::integer;
                wWeightInt=static_cast<tInt>(atof(sToken->Lexeme().c_str()));
                break;
            }
            default:
                break;
        }
        if (wFontWeight == tFontWeight::notuse) {
            const tString wLower = LexemeLowerAscii(sToken);
            if (wLower == "bold") wFontWeight = tFontWeight::bold;
            else if (wLower == "lighter") wFontWeight = tFontWeight::lighter;
            else if (wLower == "bolder") wFontWeight = tFontWeight::bolder;
            else if (wLower == "normal") wFontWeight = tFontWeight::normal;
        }
        if (wFontWeight == tFontWeight::notuse)
            return;
        m_FontCss.Weight(wFontWeight,wWeightInt);
        m_IsFont=true;

    }
    
    void tLemonFormatInterface::FontVariant(tLexerToken* sToken) {
        tFontVariant wFontVariant=tFontVariant::none;
        switch (sToken->Kind()) {
            case tKind::Normal: wFontVariant=tFontVariant::normal;  break;
            case tKind::Small_caps: wFontVariant=tFontVariant::small_caps;  break;
            default:
                break;
        }
        m_FontCss.Variant(wFontVariant);
        m_IsFont=true;
    }

    void tLemonFormatInterface::FontStretch(tLexerToken* sToken) {
        tFontStretch wFontStretch=tFontStretch::none;
        tFloat wFloat=0;
        switch (sToken->Kind()) {
            case tKind::Normal : wFontStretch=tFontStretch::normal; break;
            case tKind::Ultra_condensed : wFontStretch=tFontStretch::ultra_condensed; break;
            case tKind::Condensed : wFontStretch=tFontStretch::condensed; break;
            case tKind::Semi_condensed : wFontStretch=tFontStretch::semi_condensed; break;
            case tKind::Semi_expanded : wFontStretch=tFontStretch::semi_expanded; break;
            case tKind::Expanded : wFontStretch=tFontStretch::expanded; break;
            case tKind::Extra_expanded : wFontStretch=tFontStretch::extra_expanded; break;
            case tKind::Ultra_expanded : wFontStretch=tFontStretch::ultra_expanded; break;
            case tKind::Integer :
            case tKind::Float : {
                wFontStretch=tFontStretch::percent;
                wFloat=tFloat(atof(sToken->Lexeme().c_str()));
                m_FontCss.StretchPercent(wFloat);
                break;
            }
            default:
                break;

        }
        m_FontCss.Stretch(wFontStretch);
        m_IsFont=true;
    }
   
    void tLemonFormatInterface::FontLineHeight(tLexerToken* sToken) {
        switch (sToken->Kind()) {
            case tKind::Integer: {
                tInt wInteger=atoi(sToken->Lexeme().c_str());
                m_FontCss.LineHeight(tUnitCss(tFloat(wInteger),tUnitMetrics::number));
                break;
            }
        default:
            break;
        }
    }

    void tLemonFormatInterface::TextAlign(tLexerToken* sToken) {
        tTextAlign wTextAlign=tTextAlign::none;
        switch (sToken->Kind()) {
            case tKind::None: wTextAlign=tTextAlign::none; break;
            case tKind::Left: wTextAlign=tTextAlign::left; break;
            case tKind::Right: wTextAlign=tTextAlign::right; break;
            case tKind::Center:wTextAlign=tTextAlign::center; break;
            case tKind::Justify: wTextAlign=tTextAlign::justify; break;
            default:
                break;
        }
        m_TextCss.TextAlign(wTextAlign);
        m_IsText=true;
    }

    void tLemonFormatInterface::VerticalAlign(tLexerToken* sToken) {
        tVerticalTextAlign wVerticalTextAlign=tVerticalTextAlign::none;
        switch (sToken->Kind()) {
            case tKind::None: wVerticalTextAlign=tVerticalTextAlign::none; break;
            case tKind::Baseline: wVerticalTextAlign=tVerticalTextAlign::baseline; break;
            case tKind::Sub: wVerticalTextAlign=tVerticalTextAlign::sub; break;
            case tKind::Super: wVerticalTextAlign=tVerticalTextAlign::super; break;
            case tKind::Text_top: wVerticalTextAlign=tVerticalTextAlign::text_top; break;
            case tKind::Text_bottom: wVerticalTextAlign=tVerticalTextAlign::text_bottom; break;
            case tKind::Middle: wVerticalTextAlign=tVerticalTextAlign::middle; break;
            case tKind::Top: wVerticalTextAlign=tVerticalTextAlign::top; break;
            case tKind::Bottom: wVerticalTextAlign=tVerticalTextAlign::bottom; break;
            default:
                break;
        }
        m_TextCss.VerticalTextAlign(wVerticalTextAlign);
        m_IsText=true;
    }

    void tLemonFormatInterface::TextWrap(tLexerToken* sToken) {
        tTextWrap wTextWrap=tTextWrap::notuse;
        switch (sToken->Kind()) {
            case tKind::Wrap: wTextWrap=tTextWrap::wrap; break;
            case tKind::No_wrap: wTextWrap=tTextWrap::nowrap; break;
            default:
                break;
        }
        m_TextCss.TextWrap(wTextWrap);
        m_IsText=true;
    }
    void tLemonFormatInterface::TextRotate(tLexerToken* sToken) {
        tFloat wFloat=0;
        switch (sToken->Kind()) {
            case tKind::Float :
            case tKind::Integer : wFloat=tFloat(atof(sToken->Lexeme().c_str())); break;
            default:
                break;
        }
        m_TextCss.Rotate(wFloat);
        m_IsText=true;
    }
 
    void tLemonFormatInterface::TextDecoration(tLexerToken* sToken) {
        switch (sToken->Kind()) {
            case tKind::None : {
                m_TextCss.UnderLine(tTextDecorationLine::none);
                m_TextCss.OverLine(tTextDecorationLine::none);
                m_TextCss.LineThrough(tTextDecorationLine::none);
                break;
            }
            case tKind::Underline : m_TextCss.UnderLine(tTextDecorationLine::use); break;
            case tKind::Overline : m_TextCss.OverLine(tTextDecorationLine::use); break;
            case tKind::Line_through : m_TextCss.LineThrough(tTextDecorationLine::use); break;
            default:
                break;
        }
        m_IsText=true;
    };

    void tLemonFormatInterface::BorderStyle(tLexerToken* sToken) {
        tBorderStyle wBorderStyle=tBorderStyle::none;
        switch (sToken->Kind()) {
            case tKind::None: wBorderStyle=tBorderStyle::none; break;
            case tKind::Hidden: wBorderStyle=tBorderStyle::hidden; break;
            case tKind::Dotted: wBorderStyle=tBorderStyle::dotted; break;
            case tKind::Dashed: wBorderStyle=tBorderStyle::dashed; break;
            case tKind::Solid: wBorderStyle=tBorderStyle::solid; break;
            case tKind::Double: wBorderStyle=tBorderStyle::_double; break;
            case tKind::Groove: wBorderStyle=tBorderStyle::groove; break;
            case tKind::Ridge: wBorderStyle=tBorderStyle::ridge; break;
            case tKind::Inset: wBorderStyle=tBorderStyle::inset; break;
            case tKind::Outset:wBorderStyle=tBorderStyle::outset; break;
            default:
                break;
        }
        tKind wLastElem=m_StackKind.top();
        switch (wLastElem) {
            case tKind::Border: m_BorderRectCss.All().BorderStyle(wBorderStyle); break;
            case tKind::Border_left: m_BorderRectCss.Left().BorderStyle(wBorderStyle); break;
            case tKind::Border_top: m_BorderRectCss.Top().BorderStyle(wBorderStyle); break;
            case tKind::Border_right: m_BorderRectCss.Right().BorderStyle(wBorderStyle); break;
            case tKind::Border_bottom: m_BorderRectCss.Bottom().BorderStyle(wBorderStyle); break;
            default:
               break;
        }
        m_IsBorder=true;
    }

    void tLemonFormatInterface::PushUnit(tKind sUnit,tLexerToken* sToken) {
        // Unit
        tUnitMetrics wUnit=tUnitMetrics::none;
        switch (sUnit) {
            case tKind::Px: wUnit=tUnitMetrics::pixels; break;
            case tKind::Percent: wUnit=tUnitMetrics::percent; break;
            case tKind::In: wUnit=tUnitMetrics::inches; break;
            case tKind::Pt: wUnit=tUnitMetrics::points; break;
            case tKind::Pc: wUnit=tUnitMetrics::picas; break;
            case tKind::Cm: wUnit=tUnitMetrics::centimeters; break;
            case tKind::Mm: wUnit=tUnitMetrics::millimeters; break;
            case tKind::Em: wUnit=tUnitMetrics::em; break;
            default:
                break;
        }
 
        // Value ==============================================================
        tFloat wFloat=0;
        switch (sToken->Kind()) {
            case tKind::Float :
            case tKind::Integer : wFloat=tFloat(atof(sToken->Lexeme().c_str())); break;
            default:
                break;
        }
        tKind wLastElem=m_StackKind.top();
        tUnitCss wUnitCss=tUnitCss(wFloat,wUnit);
        switch (wLastElem) {
            case tKind::Width: m_Width=wUnitCss; break;
            case tKind::Height: m_Height=wUnitCss; break;
            case tKind::MinWidth: m_MinWidth=wUnitCss; break;
            case tKind::MaxWidth: m_MaxWidth=wUnitCss; break;
            case tKind::MinHeight: m_MinHeight=wUnitCss; break;
            case tKind::MaxHeight: m_MaxHeight=wUnitCss; break;

            // gap: the first length is both gaps, a second one is the column gap.
            case tKind::Gap: m_VectorUnitCss.push_back(wUnitCss); break;
            case tKind::Left: m_FormatRoot->LayoutCss().Left(wUnitCss); break;
            case tKind::Top: m_FormatRoot->LayoutCss().Top(wUnitCss); break;
            case tKind::Right: m_FormatRoot->LayoutCss().Right(wUnitCss); break;
            case tKind::Bottom: m_FormatRoot->LayoutCss().Bottom(wUnitCss); break;
            case tKind::Row_gap: m_FormatRoot->LayoutCss().RowGap(wUnitCss); break;
            case tKind::Column_gap: m_FormatRoot->LayoutCss().ColumnGap(wUnitCss); break;
            case tKind::Flex_basis: m_FormatRoot->LayoutCss().FlexBasis(wUnitCss); break;
            // flex: the basis waits for the grow and shrink factors.
            case tKind::Flex: m_FlexBasis = wUnitCss; break;
            case tKind::Grid_template_columns:
            case tKind::Grid_template_rows: TrackText(wUnitCss.Str()); break;

            case tKind::Font_size :
            case tKind::Font: m_FontCss.Size(wUnitCss); m_IsFont=true; break;
            
            
            case tKind::Padding: m_VectorUnitCss.push_back(wUnitCss); m_IsPadding=true; break;
            case tKind::Padding_left: m_Padding.Left(wUnitCss); m_IsPadding=true; break;
            case tKind::Padding_top: m_Padding.Top(wUnitCss); m_IsPadding=true; break;
            case tKind::Padding_right: m_Padding.Right(wUnitCss); m_IsPadding=true; break;
            case tKind::Padding_bottom: m_Padding.Bottom(wUnitCss); m_IsPadding=true; break;
            
            case tKind::Margin: m_VectorUnitCss.push_back(wUnitCss); m_IsMargin=true; break;
            case tKind::Margin_left: m_Margin.Left(wUnitCss); m_IsMargin=true; break;
            case tKind::Margin_top: m_Margin.Top(wUnitCss);  m_IsMargin=true; break;
            case tKind::Margin_right: m_Margin.Right(wUnitCss);  m_IsMargin=true; break;
            case tKind::Margin_bottom: m_Margin.Bottom(wUnitCss);  m_IsMargin=true; break;
            
            case tKind::Border: m_VectorUnitCss.push_back(wUnitCss); m_IsBorder=true;  break;
            case tKind::Border_left: m_BorderRectCss.Left().Width(wUnitCss); m_IsBorder=true; break;
            case tKind::Border_top: m_BorderRectCss.Top().Width(wUnitCss); m_IsBorder=true; break;
            case tKind::Border_right: m_BorderRectCss.Right().Width(wUnitCss); m_IsBorder=true; break;
            case tKind::Border_bottom: m_BorderRectCss.Bottom().Width(wUnitCss); m_IsBorder=true; break;
                
            case tKind::Border_radius: m_VectorUnitCss.push_back(wUnitCss); m_IsBorder=true;  break;
            case tKind::Border_top_left_radius: m_BorderRectCss.TopLeftRadius().Unit(wUnitCss);  m_IsBorder=true; break;
            case tKind::Border_top_right_radius: m_BorderRectCss.TopRightRadius().Unit(wUnitCss);  m_IsBorder=true; break;
            case tKind::Border_bottom_left_radius: m_BorderRectCss.BottomLeftRadius().Unit(wUnitCss);  m_IsBorder=true; break;
            case tKind::Border_bottom_right_radius: m_BorderRectCss.BottomRightRadius().Unit(wUnitCss);  m_IsBorder=true; break;

            // Lengths stay in source order: offset-x, offset-y, blur, spread.
            case tKind::BoxShadow: m_VectorUnitCss.push_back(wUnitCss); break;
            default:
                break;
        }
    }

    
    void tLemonFormatInterface::FormatString(tLexerToken* sToken,tLexerToken* sPrecision) {
        tString wFormatStr=sToken->Lexeme();
#ifdef debugcompil
        cout << "tLemonFormatInterface::FormatString " << sToken->Lexeme();
        if (sPrecision!=nullptr) cout<< " (" << sPrecision->Lexeme() << ")";
        cout << endl;
#endif
        m_TextCss.FormatString(wFormatStr);
      
        tFormatStringRoot* wFormatStringRoot=tApplication::Instance()->FormatStringRoot();
        // Saerch
        
        tFormatStringType wFormatStringType=wFormatStringRoot->StringKey2FormatStringType(wFormatStr);
        // Format String predefined
        if (wFormatStringType!=tFormatStringType::none) {
            if (sPrecision!=nullptr) {
    #ifdef debugcompil
                cout << "Precision value " << atoi(sPrecision->Lexeme().c_str()) << endl;
    #endif
                tShort wPrecision=tShort(atoi(sPrecision->Lexeme().c_str()));
                m_TextCss.Precision(tByte(wPrecision));
            } else {
                m_TextCss.Precision(tByte(wFormatStringRoot->DefaultPrecision(wFormatStringType)));
            }
    #ifdef debugcompil
            cout << "No precision value" << endl;
    #endif
            tFormatStringFamily wFormatStringFamily=wFormatStringRoot->StringKey2FormatStringFamily(wFormatStr);
            if (wFormatStringFamily==tFormatStringFamily::accounting) {
                m_TextCss.Money(tApplication::Instance()->Locale()->UnitMoney());
            }
          
            m_IsText=true;
            return;
        } else {
            // Format String Excel
            tFormatString* wFormatString= m_TextCss.FormatString();
            if (wFormatString->ExcelFormat(wFormatStr)) {
                tApplication* wApplication=tApplication::Instance();
                if (wFormatString->FormatType()==tFormatStringType::excelnumber) {
                   tNumberFormatter* wNumberFormatter=wApplication->NumberFormatter();
                   
                   // Parse the Excel format string to extract formatting information
                   auto wFormatParser = wNumberFormatter->GetFormatParser(wFormatStr);
                   if (wFormatParser && wFormatParser->IsValid()) {
                       // Get currency symbol
                       tString wCurrencySymbol = wFormatParser->GetCurrencySymbol();
                       
                       // Get decimal separator
                       tString wDecimalSeparator = wFormatParser->GetDecimalSeparator();
                       
                       // Get thousands separator
                       tString wThousandsSeparator = wFormatParser->GetThousandsSeparator();
                       
                       // Get number of decimal places
                       tInt wDecimalPlaces = wFormatParser->GetDecimalPlaces();
                       
                       // You can now use these extracted information for your formatting logic
                       // For example, you could set CSS properties based on these values
                       if (!wCurrencySymbol.empty()) {
                           // Set currency symbol in CSS
                            //m_TextCss.CurrencySymbol(wCurrencySymbol);
                       }
                       
                       if (!wDecimalSeparator.empty()) {
                           // Set decimal separator in CSS
                           //m_TextCss.DecimalSeparator(wDecimalSeparator);
                       }
                       
                       if (wDecimalPlaces > 0) {
                           // Set precision based on decimal places
                           m_TextCss.Precision(tByte(wDecimalPlaces));
                       }
                       
                       // Debug output to see what was parsed
#ifdef debugcompil
                       tInt wIntegerDigits = wFormatParser->GetIntegerDigits();
                       tBool wHasPercent = wFormatParser->HasPercent();
                       const tVectorExcelFormatElement& wElements = wFormatParser->GetElements();
                       tString wIntegerPart = wFormatParser->GetIntegerPart();
                       tString wDecimalPart = wFormatParser->GetDecimalPart();
                       cout << "Parsed Excel format: " << wFormatStr << endl;
                       cout << "Currency Symbol: '" << wCurrencySymbol << "'" << endl;
                       cout << "Decimal Separator: '" << wDecimalSeparator << "'" << endl;
                       cout << "Thousands Separator: '" << wThousandsSeparator << "'" << endl;
                       cout << "Decimal Places: " << wDecimalPlaces << endl;
                       cout << "Integer Digits: " << wIntegerDigits << endl;
                       cout << "Has Percent: " << (wHasPercent ? "true" : "false") << endl;
                       cout << "Integer Part Pattern: '" << wIntegerPart << "'" << endl;
                       cout << "Decimal Part Pattern: '" << wDecimalPart << "'" << endl;
                       cout << "Number of Elements: " << wElements.size() << endl;
#endif
                       m_IsText=true;
                       return;
                   }
                } else {
                    if (wFormatString->FormatType()==tFormatStringType::exceldate) {
                        tDateFormatter* wDateFormatter=wApplication->DateFormatter();
                        // Parse the Excel format string to extract formatting information
                        auto wFormatParser = wDateFormatter->GetFormatParser(wFormatStr);
                        tString wExcelFormat = wFormatString->FormatExcel();
                        if (wFormatParser && wFormatParser->IsValid()) {
                            m_TextCss.ExcelFormatString(wFormatStr);
                            m_IsText=true;
                            return;
                        }
                    }
                }
            }
        }
       
#ifdef debugcompil
        cout << "tLemonFormatInterface::FormatString end error format" << endl;
#endif
        //Error
        CompilError(true);
        Error("Bad format string : " + wFormatStr, 1, 1);
    }

    void tLemonFormatInterface::FormatStringMoney(tLexerToken* sToken,tLexerToken* sMoney,tLexerToken* sPrecision) {
#ifdef debugcompil
        cout << "FormatStringMoney " << sToken->Lexeme() << ":" << sMoney->Lexeme() << ":" << sPrecision->Lexeme() << endl;
#endif
        m_TextCss.FormatString(sToken->Lexeme());
        
        tString wMoneyStr=sMoney->Lexeme();
        m_TextCss.Money(UnitMoney(wMoneyStr));
        
        if (sPrecision!=nullptr) {
#ifdef debugcompil
            cout << "Precision value " << sPrecision->Lexeme() << endl;
#endif
            m_TextCss.Precision(tByte(stoi(sPrecision->Lexeme())));
        } else {
#ifdef debugcompil
            cout << "No precision value" << endl;
#endif
            tFormatStringRoot* wFormatStringRoot=tApplication::Instance()->FormatStringRoot();
            // Search default value in format
            tFormatStringType wFormatStringType=wFormatStringRoot->StringKey2FormatStringType(sToken->Lexeme());
            m_TextCss.Precision(tByte(wFormatStringRoot->DefaultPrecision(wFormatStringType)));
        }
        m_IsText=true;
    }

    void* tLemonFormatInterface::LemonParser() { return(m_LemonParser); }
    void tLemonFormatInterface::LemonParser(void* sLemonParser) { m_LemonParser = sLemonParser; }

    void tLemonFormatInterface::CompilError(tBool sValue) {
        m_CompilError = sValue;
    }

    tBool tLemonFormatInterface::CompilError() { return(m_CompilError);}

    void tLemonFormatInterface::Error(tString sLexerError,tInt sLine, tInt sCol) {
        m_Error=sLexerError;
        m_ErrorLine=sLine;
        m_ErrorColumn=sCol;
 #ifdef debugcompil
        cerr << "Error: " <<  ErrorWithDetail() << endl;
#endif
    }

    tString tLemonFormatInterface::ErrorWithDetail() {
        tStringStream wStreamError;
        wStreamError << m_Error << " [";
        tString wError=m_Code;
        if (wError.find('\n') != std::string::npos) {
            wStreamError << m_ErrorLine << ",";
        }
        wStreamError << m_ErrorColumn << "]";
        
        // Split the code into lines
        std::vector<tString> wLines;
        std::istringstream iss(wError);
        tString wLine;
        
        // Handle single line case
        if (wError.find('\n') == std::string::npos) {
            wLines.push_back(wError);
        } else {
            while (std::getline(iss, wLine)) {
                wLines.push_back(wLine);
            }
        }

        // Check if the line number is valid
        if (m_ErrorLine <= 0 || m_ErrorLine > static_cast<tInt>(wLines.size())) {
            wError+="empty !";
        } else {
            // Calculate the position in the original string
            tInt position = 0;
            for (tInt i = 0; i < m_ErrorLine - 1; i++) {
                position += tInt(wLines[i].length()) + 1; // +1 for the newline character
            }
            position += m_ErrorColumn;

            // Insert the "^" character at the error position
            wError.insert(position, "^....");
        }
        wStreamError << "->" << wError;
        return(wStreamError.str());
    }

    tString tLemonFormatInterface::Error() { return(m_Error); }

    tInt tLemonFormatInterface::ErrorColumn() { return(m_ErrorColumn); }

    tInt tLemonFormatInterface::ErrorLine() { return(m_ErrorLine); }    

    void tLemonFormatInterface::Debug() {
    }
} // end of namespace
