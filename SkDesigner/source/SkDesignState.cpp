//=============================================================================
// SkDesignState.cpp
//=============================================================================
#include "../include/SkDesignState.hpp"

namespace SkUI {

    tDesignState& DesignState() {
        static tDesignState sState;
        return sState;
    }

}
