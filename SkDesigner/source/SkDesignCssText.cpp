//=============================================================================
// SkDesignCssText.cpp
//=============================================================================
#include "../include/SkDesignCssText.hpp"

namespace SkUI {

namespace {

    tBool IsBlank(tChar sChar) {
        return (sChar == ' ') || (sChar == '\t') || (sChar == '\n') || (sChar == '\r');
    }

    tBool IsCommentStart(const tString& sText, size_t sIndex) {
        return (sText[sIndex] == '/') && (sIndex + 1 < sText.size()) && (sText[sIndex + 1] == '*');
    }

    // Index after the comment or the string that starts at sIndex. An unclosed comment runs to
    // the end. An unclosed string stops at the end of its line.
    size_t SkipQuoted(const tString& sText, size_t sIndex) {
        if (IsCommentStart(sText, sIndex)) {
            size_t wEnd = sText.find("*/", sIndex + 2);
            return (wEnd == tString::npos) ? sText.size() : wEnd + 2;
        }
        tChar wQuote = sText[sIndex];
        size_t wIndex = sIndex + 1;
        while ((wIndex < sText.size()) && (sText[wIndex] != wQuote) && (sText[wIndex] != '\n')) {
            wIndex += (sText[wIndex] == '\\') ? 2 : 1;
        }
        return (wIndex < sText.size()) ? wIndex + 1 : sText.size();
    }

    tBool StartsQuoted(const tString& sText, size_t sIndex) {
        return (sText[sIndex] == '"') || (sText[sIndex] == '\'') || IsCommentStart(sText, sIndex);
    }

    // Index of the first character that is not a blank or a comment.
    size_t SkipBlank(const tString& sText, size_t sIndex, size_t sEnd) {
        while (sIndex < sEnd) {
            if (IsBlank(sText[sIndex])) {
                sIndex++;
            } else if (IsCommentStart(sText, sIndex)) {
                sIndex = SkipQuoted(sText, sIndex);
            } else {
                break;
            }
        }
        return (sIndex < sEnd) ? sIndex : sEnd;
    }

    size_t TrimEnd(const tString& sText, size_t sBegin, size_t sEnd) {
        while ((sEnd > sBegin) && IsBlank(sText[sEnd - 1])) {
            sEnd--;
        }
        return sEnd;
    }

    tString Trim(const tString& sText) {
        size_t wBegin = 0;
        while ((wBegin < sText.size()) && IsBlank(sText[wBegin])) {
            wBegin++;
        }
        size_t wEnd = TrimEnd(sText, wBegin, sText.size());
        return sText.substr(wBegin, wEnd - wBegin);
    }

    // Index of the brace that closes the block opened just before sBegin, or sEnd.
    size_t FindBlockEnd(const tString& sText, size_t sBegin, size_t sEnd) {
        tInt wDepth = 1;
        size_t wIndex = sBegin;
        while (wIndex < sEnd) {
            if (StartsQuoted(sText, wIndex)) {
                wIndex = SkipQuoted(sText, wIndex);
                continue;
            }
            if (sText[wIndex] == '{') {
                wDepth++;
            } else if (sText[wIndex] == '}') {
                wDepth--;
                if (wDepth == 0) {
                    return wIndex;
                }
            }
            wIndex++;
        }
        return sEnd;
    }

    void ParseDeclarations(const tString& sText, tCssRule& sRule) {
        size_t wIndex = sRule.m_BodyBegin;
        while (wIndex < sRule.m_BodyEnd) {
            wIndex = SkipBlank(sText, wIndex, sRule.m_BodyEnd);
            if (wIndex >= sRule.m_BodyEnd) {
                break;
            }
            size_t wBegin = wIndex;
            // The end of the declaration: a ';' outside the parentheses, the strings and the comments.
            tInt wParen = 0;
            size_t wColon = tString::npos;
            while (wIndex < sRule.m_BodyEnd) {
                if (StartsQuoted(sText, wIndex)) {
                    wIndex = SkipQuoted(sText, wIndex);
                    continue;
                }
                tChar wChar = sText[wIndex];
                if (wChar == '(') {
                    wParen++;
                } else if ((wChar == ')') && (wParen > 0)) {
                    wParen--;
                } else if ((wChar == ':') && (wParen == 0) && (wColon == tString::npos)) {
                    wColon = wIndex;
                } else if ((wChar == ';') && (wParen == 0)) {
                    break;
                }
                wIndex++;
            }
            size_t wSegmentEnd = (wIndex < sRule.m_BodyEnd) ? wIndex : sRule.m_BodyEnd;
            tBool wSemicolon = (wIndex < sRule.m_BodyEnd);
            if (wIndex < sRule.m_BodyEnd) {
                wIndex++;
            }
            if (wColon == tString::npos) {
                // Not a declaration (a stray word): the edits leave it alone.
                continue;
            }
            tCssDeclaration wDeclaration;
            wDeclaration.m_Begin = wBegin;
            wDeclaration.m_End = wSemicolon ? wSegmentEnd + 1 : wSegmentEnd;
            wDeclaration.m_HasSemicolon = wSemicolon;
            wDeclaration.m_NameBegin = wBegin;
            wDeclaration.m_NameEnd = TrimEnd(sText, wBegin, wColon);
            wDeclaration.m_Name = sText.substr(wDeclaration.m_NameBegin, wDeclaration.m_NameEnd - wDeclaration.m_NameBegin);
            size_t wValueBegin = wColon + 1;
            while ((wValueBegin < wSegmentEnd) && IsBlank(sText[wValueBegin])) {
                wValueBegin++;
            }
            wDeclaration.m_ValueBegin = wValueBegin;
            wDeclaration.m_ValueEnd = TrimEnd(sText, wValueBegin, wSegmentEnd);
            wDeclaration.m_Value = sText.substr(wValueBegin, wDeclaration.m_ValueEnd - wValueBegin);
            sRule.m_Declarations.push_back(wDeclaration);
        }
    }

    // What a selector, a name or a value may not hold: it would change the structure of the text.
    tBool HasAny(const tString& sText, const tChar* sForbidden) {
        return sText.find_first_of(sForbidden) != tString::npos;
    }

    tBool ValidSelector(const tString& sSelector) {
        return !sSelector.empty() && !HasAny(sSelector, "{};");
    }

    tBool ValidName(const tString& sName) {
        return !sName.empty() && !HasAny(sName, "{}:; \t\r\n");
    }

    tBool ValidValue(const tString& sValue) {
        return !sValue.empty() && !HasAny(sValue, "{};");
    }

    // The rule and, when sDeclaration is not negative, the declaration of an index pair.
    tBool Locate(const tVectorCssRule& sRules, tInt sRule, tInt sDeclaration, const tCssRule*& sFoundRule) {
        if ((sRule < 0) || (sRule >= static_cast<tInt>(sRules.size()))) {
            return false;
        }
        sFoundRule = &sRules[static_cast<size_t>(sRule)];
        if (sDeclaration < 0) {
            return true;
        }
        return sDeclaration < static_cast<tInt>(sFoundRule->m_Declarations.size());
    }

    // Removes [sBegin, sEnd). When that leaves a line empty, the line goes too.
    void EraseWholeLines(tString& sText, size_t sBegin, size_t sEnd) {
        size_t wBegin = sBegin;
        while ((wBegin > 0) && ((sText[wBegin - 1] == ' ') || (sText[wBegin - 1] == '\t'))) {
            wBegin--;
        }
        size_t wEnd = sEnd;
        while ((wEnd < sText.size()) && ((sText[wEnd] == ' ') || (sText[wEnd] == '\t'))) {
            wEnd++;
        }
        tBool wLineStart = (wBegin == 0) || (sText[wBegin - 1] == '\n');
        if (wLineStart && (wEnd < sText.size()) && (sText[wEnd] == '\r')) {
            wEnd++;
        }
        if (wLineStart && (wEnd < sText.size()) && (sText[wEnd] == '\n')) {
            wEnd++;
            sText.erase(wBegin, wEnd - wBegin);
        } else {
            sText.erase(sBegin, sEnd - sBegin);
        }
    }

} // namespace

    tVectorCssRule ParseCssRules(const tString& sText) {
        tVectorCssRule wRules;
        size_t wIndex = 0;
        while (wIndex < sText.size()) {
            wIndex = SkipBlank(sText, wIndex, sText.size());
            if (wIndex >= sText.size()) {
                break;
            }
            if (sText[wIndex] == '@') {
                // An at-rule ends at its ';' or after its block.
                while (wIndex < sText.size() && sText[wIndex] != ';' && sText[wIndex] != '{') {
                    wIndex = StartsQuoted(sText, wIndex) ? SkipQuoted(sText, wIndex) : wIndex + 1;
                }
                if ((wIndex < sText.size()) && (sText[wIndex] == '{')) {
                    wIndex = FindBlockEnd(sText, wIndex + 1, sText.size());
                }
                wIndex = (wIndex < sText.size()) ? wIndex + 1 : sText.size();
                continue;
            }
            size_t wBegin = wIndex;
            while ((wIndex < sText.size()) && (sText[wIndex] != '{')) {
                wIndex = StartsQuoted(sText, wIndex) ? SkipQuoted(sText, wIndex) : wIndex + 1;
            }
            if (wIndex >= sText.size()) {
                break;
            }
            tCssRule wRule;
            wRule.m_Begin = wBegin;
            wRule.m_SelectorBegin = wBegin;
            wRule.m_SelectorEnd = TrimEnd(sText, wBegin, wIndex);
            wRule.m_Selector = sText.substr(wBegin, wRule.m_SelectorEnd - wBegin);
            wRule.m_BodyBegin = wIndex + 1;
            wRule.m_BodyEnd = FindBlockEnd(sText, wRule.m_BodyBegin, sText.size());
            if (wRule.m_BodyEnd >= sText.size()) {
                break;
            }
            wRule.m_End = wRule.m_BodyEnd + 1;
            ParseDeclarations(sText, wRule);
            wRules.push_back(wRule);
            wIndex = wRule.m_End;
        }
        return wRules;
    }

    tBool CssSetSelector(tString& sText, tInt sRule, const tString& sSelector) {
        tVectorCssRule wRules = ParseCssRules(sText);
        const tCssRule* wRule = nullptr;
        tString wSelector = Trim(sSelector);
        if (!Locate(wRules, sRule, -1, wRule) || !ValidSelector(wSelector)) {
            return false;
        }
        sText.replace(wRule->m_SelectorBegin, wRule->m_SelectorEnd - wRule->m_SelectorBegin, wSelector);
        return true;
    }

    tBool CssSetName(tString& sText, tInt sRule, tInt sDeclaration, const tString& sName) {
        tVectorCssRule wRules = ParseCssRules(sText);
        const tCssRule* wRule = nullptr;
        tString wName = Trim(sName);
        if (!Locate(wRules, sRule, sDeclaration, wRule) || (sDeclaration < 0) || !ValidName(wName)) {
            return false;
        }
        const tCssDeclaration& wDeclaration = wRule->m_Declarations[static_cast<size_t>(sDeclaration)];
        sText.replace(wDeclaration.m_NameBegin, wDeclaration.m_NameEnd - wDeclaration.m_NameBegin, wName);
        return true;
    }

    tBool CssSetValue(tString& sText, tInt sRule, tInt sDeclaration, const tString& sValue) {
        tVectorCssRule wRules = ParseCssRules(sText);
        const tCssRule* wRule = nullptr;
        tString wValue = Trim(sValue);
        if (!Locate(wRules, sRule, sDeclaration, wRule) || (sDeclaration < 0) || !ValidValue(wValue)) {
            return false;
        }
        const tCssDeclaration& wDeclaration = wRule->m_Declarations[static_cast<size_t>(sDeclaration)];
        sText.replace(wDeclaration.m_ValueBegin, wDeclaration.m_ValueEnd - wDeclaration.m_ValueBegin, wValue);
        return true;
    }

    tBool CssAddDeclaration(tString& sText, tInt sRule, const tString& sName, const tString& sValue) {
        tVectorCssRule wRules = ParseCssRules(sText);
        const tCssRule* wRule = nullptr;
        tString wName = Trim(sName);
        tString wValue = Trim(sValue);
        if (!Locate(wRules, sRule, -1, wRule) || !ValidName(wName) || !ValidValue(wValue)) {
            return false;
        }
        // The blanks before the closing brace are replaced: the new line goes after the last
        // thing the body holds. That last thing is a declaration without ';' only when the
        // text of the user left it so.
        size_t wTail = TrimEnd(sText, wRule->m_BodyBegin, wRule->m_BodyEnd);
        tBool wNeedSemicolon = false;
        if (wTail > wRule->m_BodyBegin) {
            tChar wLast = sText[wTail - 1];
            tBool wComment = (wLast == '/') && (wTail >= 2) && (sText[wTail - 2] == '*');
            wNeedSemicolon = (wLast != ';') && !wComment;
        }
        tString wInsert = wNeedSemicolon ? ";" : "";
        wInsert += "\n    " + wName + ": " + wValue + ";\n";
        sText.replace(wTail, wRule->m_BodyEnd - wTail, wInsert);
        return true;
    }

    tBool CssDeleteDeclaration(tString& sText, tInt sRule, tInt sDeclaration) {
        tVectorCssRule wRules = ParseCssRules(sText);
        const tCssRule* wRule = nullptr;
        if (!Locate(wRules, sRule, sDeclaration, wRule) || (sDeclaration < 0)) {
            return false;
        }
        const tCssDeclaration& wDeclaration = wRule->m_Declarations[static_cast<size_t>(sDeclaration)];
        EraseWholeLines(sText, wDeclaration.m_Begin, wDeclaration.m_End);
        return true;
    }

    tBool CssAddRule(tString& sText, const tString& sSelector) {
        tString wSelector = Trim(sSelector);
        if (!ValidSelector(wSelector)) {
            return false;
        }
        size_t wEnd = TrimEnd(sText, 0, sText.size());
        sText.erase(wEnd);
        if (!sText.empty()) {
            sText += "\n\n";
        }
        sText += wSelector + " {\n}\n";
        return true;
    }

    tBool CssDeleteRule(tString& sText, tInt sRule) {
        tVectorCssRule wRules = ParseCssRules(sText);
        const tCssRule* wRule = nullptr;
        if (!Locate(wRules, sRule, -1, wRule)) {
            return false;
        }
        EraseWholeLines(sText, wRule->m_Begin, wRule->m_End);
        return true;
    }

}
