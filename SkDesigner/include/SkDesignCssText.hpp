//=============================================================================
// SkDesignCssText.hpp
// A CSS text seen as rules and declarations, and small edits of that text.
// The text stays the document: an edit changes only the characters it names,
// so the comments, the order and the layout of the rest are kept. Nothing here
// knows the widgets or the style pool.
//=============================================================================
#ifndef SkDesignCssText_hpp
#define SkDesignCssText_hpp

#include <SkTypes.hpp>

#include <vector>

using namespace SkRoot;

namespace SkUI {

    /// @brief One "name: value;" of a rule. Offsets are in the parsed text.
    struct tCssDeclaration {
        tString m_Name;
        tString m_Value;
        size_t  m_NameBegin = 0;
        size_t  m_NameEnd = 0;
        size_t  m_ValueBegin = 0;
        size_t  m_ValueEnd = 0;
        /// First character of the name, and the end of the declaration, after its ';' when it has one.
        size_t  m_Begin = 0;
        size_t  m_End = 0;
        tBool   m_HasSemicolon = false;
    };

    /// @brief One "selector { declarations }". At-rules are not rules: they are skipped.
    struct tCssRule {
        tString m_Selector;
        size_t  m_SelectorBegin = 0;
        size_t  m_SelectorEnd = 0;
        /// From the selector to after the closing brace.
        size_t  m_Begin = 0;
        size_t  m_End = 0;
        /// After the opening brace, and the closing brace itself.
        size_t  m_BodyBegin = 0;
        size_t  m_BodyEnd = 0;
        std::vector<tCssDeclaration> m_Declarations;
    };

    typedef std::vector<tCssRule> tVectorCssRule;

    /// @brief Rules of a text, in the order of the text. Comments and strings are skipped.
    /// A rule whose brace is never closed ends the list.
    tVectorCssRule ParseCssRules(const tString& sText);

    /// @name Edits
    /// Each edit parses sText again, so an index is the position in ParseCssRules of the text as
    /// it is now. They return false, and leave the text, when an index or a name is not valid.
    /// @{
    tBool CssSetSelector(tString& sText, tInt sRule, const tString& sSelector);
    tBool CssSetName(tString& sText, tInt sRule, tInt sDeclaration, const tString& sName);
    tBool CssSetValue(tString& sText, tInt sRule, tInt sDeclaration, const tString& sValue);
    /// Appends "name: value;" at the end of the rule. A last declaration without ';' gets one.
    tBool CssAddDeclaration(tString& sText, tInt sRule, const tString& sName, const tString& sValue);
    tBool CssDeleteDeclaration(tString& sText, tInt sRule, tInt sDeclaration);
    /// Appends an empty rule at the end of the text.
    tBool CssAddRule(tString& sText, const tString& sSelector);
    tBool CssDeleteRule(tString& sText, tInt sRule);
    /// @}

}

#endif
