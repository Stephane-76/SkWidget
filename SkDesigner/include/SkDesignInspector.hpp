//=============================================================================
// SkDesignInspector.hpp
// The property list of the selected widget.
//=============================================================================
#ifndef SkDesignInspector_hpp
#define SkDesignInspector_hpp

#include <SkWindow.hpp>

namespace SkUI {

    /// @brief Show the properties of a widget. nullptr shows the list disabled.
    void RefreshProperties(tWindow* sWindow, tWidget* sWidget);

    /// @brief Write the edited fields onto the selected widget.
    /// @param[in] sRecordUndo true for a text field written with Return
    void CommitProperties(tWindow* sWindow, tBool sRecordUndo = false);

    /// @brief Put the last loaded or committed text back into every field.
    void RestorePropertyFields();

    /// @brief Build the empty list. Called once after the frame is loaded.
    void ConnectProperties(tWindow* sWindow);

}

#endif
