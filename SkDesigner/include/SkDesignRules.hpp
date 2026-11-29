//=============================================================================
// SkDesignRules.hpp
// The rule editor of the Styles panel: the rules of the design CSS in a list and the
// declarations of the selected rule in fields. The text of the panel stays the
// document. Each write changes only the characters of one selector, name or value
// (SkDesignCssText), then the rules are ordered (:root first, then by selector) and
// the styles are applied again.
//=============================================================================
#ifndef SkDesignRules_hpp
#define SkDesignRules_hpp

#include <SkWindow.hpp>

namespace SkUI {

    /// @brief Build the declaration fields and connect the Rules toggle and the rule buttons.
    /// Call it once, after shell.xml is loaded.
    void ConnectRuleEditor(tWindow* sWindow);

    /// @brief Read the rules again from the text of the Styles panel. Call it when that text was
    /// replaced from outside (a design was opened). Does nothing while the text view is shown.
    void RefreshRuleEditor(tWindow* sWindow);

    /// @brief Make sure the CSS of the design has the rule ".sClass", the class a widget of that
    /// type has when it has none (".button", ".label"). A missing rule is added with the
    /// default look of a placed widget and one undo step. An existing rule is left as it is.
    /// @return true when a rule was added
    tBool SeedTypeRule(tWindow* sWindow, const tString& sClass);

}

#endif
