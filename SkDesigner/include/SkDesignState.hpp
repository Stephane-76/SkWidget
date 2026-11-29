//=============================================================================
// SkDesignState.hpp
// State shared by the designer modules: the inspector, the selection layer,
// the drop code and the edit commands.
//=============================================================================
#ifndef SkDesignState_hpp
#define SkDesignState_hpp

#include <SkWindow.hpp>
#include <SkTextEditor.hpp>

#include <map>
#include <vector>

namespace SkUI {

    typedef std::vector<tPropertyDesc> tVectorPropertyDesc;
    typedef std::vector<tTextEditor*> tVectorTextEditor;
    typedef std::map<tTextEditor*, SkRoot::t16String> tMapPropertyOrigin;

    struct tDesignState {
        // True while the fields are being filled from the selection, so a signal does not write back.
        tBool m_FillingProperties = false;
        // Up or Down is moving the focus. Leaving the field must not write it.
        tBool m_MovingProperty = false;
        // Value last loaded or committed, so Escape can put the field back.
        tMapPropertyOrigin m_PropertyOrigin;
        // Names of the rows currently built. A different widget class rebuilds them.
        tString m_PropertySignature;
        // Run hides the selection layer so the page receives clicks. Design is the editor.
        tBool m_Running = false;
        // Name of the file last opened or saved. Proposed again by the next save.
        tString m_FileName;
    };

    /// @brief The one state of the designer window.
    tDesignState& DesignState();

}

#endif
