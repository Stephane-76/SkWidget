//=============================================================================
// SkDesignFile.hpp
// Open and save the designed page with the file dialog of the system.
//=============================================================================
#ifndef SkDesignFile_hpp
#define SkDesignFile_hpp

#include <SkWindow.hpp>

namespace SkUI {

    /// @brief Connect the New, Open and Save buttons, and Command+N, Command+O and Command+S.
    ///        The File menu, when the shell has one, uses the same actions.
    void ConnectFileCommands(tWindow* sWindow);

}

#endif
