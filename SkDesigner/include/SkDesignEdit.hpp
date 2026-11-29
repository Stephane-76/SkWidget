//=============================================================================
// SkDesignEdit.hpp
// Edit commands of the designer: delete, undo, redo, and the Run toggle.
//=============================================================================
#ifndef SkDesignEdit_hpp
#define SkDesignEdit_hpp

#include <SkWindow.hpp>

namespace SkUI {

    /// @brief Command+Z, Shift+Command+Z, Backspace and Delete, plus the toolbar buttons.
    void ConnectUndoKeys(tWindow* sWindow);

    /// @brief Run steps the selection layer aside so the page receives clicks.
    void SetRunMode(tWindow* sWindow, tBool sRun);

}

#endif
