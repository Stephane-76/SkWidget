//=============================================================================
// SkDesigner. xml/shell.xml is the frame: a widget palette, the design
// surface, and a property list. css/app.css styles the frame.
//=============================================================================
#ifndef SkDesignerMain_hpp
#define SkDesignerMain_hpp

#include <SkWindow.hpp>

namespace SkUI {

    /// @brief Load css/app.css and xml/shell.xml, then connect the palette.
    /// @param[in] sWindow Application window
    /// @return tBool false when a file is missing or the CSS does not parse
    tBool LoadDesigner(tWindow* sWindow);

    /// @brief Write one line into the Status bar.
    /// @param[in] sWindow Application window
    /// @param[in] sText Text to show
    void ShowStatus(tWindow* sWindow, const tString& sText);

}

#endif
