//=============================================================================
// SkDesignCssProps.cpp
//=============================================================================
#include "../include/SkDesignCssProps.hpp"

#include <algorithm>

namespace SkUI {

namespace {

    // The property names of the grammar (SkLemonFormat.y), by family. A family stays short
    // enough to be read at a glance.
    const std::vector<tCssGroup> k_Groups = {
        { "Appearance", { "background-color", "color", "opacity", "accent-color", "accent-off",
                          "box-shadow", "cursor" } },
        { "Text", { "text-align", "vertical-align", "text-decoration-line", "text-wrap",
                    "text-rotate" } },
        // "font" (the shorthand) stays text. font-family and font-name both take a quoted
        // family, so the rule editor shows the installed fonts for either.
        { "Font", { "font-family", "font-name", "font-size", "font-style",
                    "font-weight", "font-variant", "font-stretch", "line-height" } },
        { "Size", { "width", "height", "min-width", "max-width", "min-height", "max-height" } },
        { "Spacing", { "margin", "margin-top", "margin-right", "margin-bottom", "margin-left",
                       "padding", "padding-top", "padding-right", "padding-bottom",
                       "padding-left" } },
        { "Border", { "border", "border-top", "border-right", "border-bottom", "border-left",
                      "border-radius", "border-top-left-radius", "border-top-right-radius",
                      "border-bottom-right-radius", "border-bottom-left-radius" } },
        { "Position", { "display", "position", "left", "top", "right", "bottom", "z-index" } },
        { "Flex", { "flex-direction", "flex-wrap", "justify-content", "align-items",
                    "align-content", "justify-items", "flex", "flex-grow", "flex-shrink",
                    "flex-basis" } },
        { "Grid and gaps", { "gap", "row-gap", "column-gap", "grid-template-columns",
                             "grid-template-rows", "grid-column", "grid-row" } },
    };

    // The same names, sorted, for the lookup.
    const std::vector<tString> k_Properties = [] {
        std::vector<tString> wAll;
        for (const tCssGroup& wGroup : k_Groups) {
            wAll.insert(wAll.end(), wGroup.m_Properties.begin(), wGroup.m_Properties.end());
        }
        std::sort(wAll.begin(), wAll.end());
        return wAll;
    }();

    struct tChoices {
        const tChar* m_Property;
        const tChar* m_Words;
    };

    // Same words as the lexer and the name tables of SkFormatCss.cpp.
    const tChoices k_Choices[] = {
        { "display", "block|inline|inline-block|flex|grid|none" },
        { "position", "relative|absolute|fixed" },
        { "flex-direction", "row|column" },
        { "flex-wrap", "nowrap|wrap" },
        { "justify-content", "flex-start|flex-end|center|space-between|space-around|space-evenly" },
        { "align-items", "stretch|flex-start|flex-end|center" },
        { "justify-items", "stretch|flex-start|flex-end|center" },
        { "align-content", "stretch|flex-start|flex-end|center" },
        { "cursor", "default|arrow|pointer|text|wait|crosshair|move|ew-resize|ns-resize|nesw-resize|nwse-resize|not-allowed|none" },
        { "text-align", "left|right|center|justify|none" },
        { "vertical-align", "baseline|sub|super|text-top|text-bottom|middle|top|bottom|none" },
        { "text-decoration-line", "none|underline|overline|line-through" },
        { "text-wrap", "wrap|nowrap" },
        { "font-style", "normal|italic|none" },
        { "font-weight", "normal|bold|lighter|bolder|100|200|300|400|500|600|700|800|900|none" },
    };

}

    const std::vector<tCssGroup>& CssGroups() { return k_Groups; }

    const std::vector<tString>& CssProperties() { return k_Properties; }

    tBool CssIsProperty(const tString& sName) {
        return std::binary_search(k_Properties.begin(), k_Properties.end(), sName);
    }

    tString CssValueChoices(const tString& sProperty) {
        for (const tChoices& wChoices : k_Choices) {
            if (sProperty == wChoices.m_Property) {
                return wChoices.m_Words;
            }
        }
        return tString();
    }

    tBool CssIsColor(const tString& sProperty) {
        return (sProperty == "color") || (sProperty == "background-color");
    }

    tBool CssIsFontName(const tString& sProperty) {
        return (sProperty == "font-name") || (sProperty == "font-family");
    }

}
