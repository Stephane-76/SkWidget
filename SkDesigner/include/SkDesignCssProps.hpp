//=============================================================================
// SkDesignCssProps.hpp
// The CSS properties the style engine understands, grouped by family, and the
// values of the ones that take a word from a closed list. The rule editor shows
// them as lists. Nothing here knows the widgets or the style pool.
//=============================================================================
#ifndef SkDesignCssProps_hpp
#define SkDesignCssProps_hpp

#include <SkTypes.hpp>

#include <vector>

using namespace SkRoot;

namespace SkUI {

    /// @brief A family of properties, as shown in the first level of the property list.
    struct tCssGroup {
        tString              m_Name;
        std::vector<tString> m_Properties;
    };

    /// @brief The families in display order. Every property is in exactly one of them.
    const std::vector<tCssGroup>& CssGroups();

    /// @brief Every property name the engine reads, in alphabetical order.
    const std::vector<tString>& CssProperties();

    /// @brief True when sName is one of CssProperties().
    tBool CssIsProperty(const tString& sName);

    /// @brief The words a property accepts, as a "a|b|c" list. Empty when the value is free
    /// text (a length, a color, a font name...), or when the property is unknown.
    tString CssValueChoices(const tString& sProperty);

    /// @brief True when the value of the property is a color, so the rule editor offers the
    /// color picker next to the text ("color" and "background-color").
    tBool CssIsColor(const tString& sProperty);

    /// @brief True for "font-name" and "font-family": the value is the quoted name of a font,
    /// which the rule editor shows as a list of the installed fonts.
    tBool CssIsFontName(const tString& sProperty);

}

#endif
