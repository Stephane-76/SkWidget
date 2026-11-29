//=============================================================================
// SkExample sample. xml/shell.xml is the frame (navigation bar, content area,
// status bar), every screen, and the styles.
//=============================================================================
#ifndef SkUIMain_hpp
#define SkUIMain_hpp

#include <SkWindow.hpp>

namespace SkUI {

    /// @brief Load xml/shell.xml (styles and screens), then show the first screen.
    /// @param[in] sWindow Application window
    /// @return tBool false when a file is missing or the CSS does not parse
    tBool LoadExample(tWindow* sWindow);

    /// @brief Write one line into the Status bar of the shell. Shared by the screens.
    /// @param[in] sWindow Application window
    /// @param[in] sText Text to show
    void ShowStatus(tWindow* sWindow, const tString& sText);

}

#endif
