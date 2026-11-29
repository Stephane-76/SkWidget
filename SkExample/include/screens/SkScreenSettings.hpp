//=============================================================================
// SkScreenSettings.hpp
// Settings screen of SkExample: checks, radios, switches, toggles and slider (xml/shell.xml, screen Settings).
//=============================================================================
#ifndef SkScreenSettings_hpp
#define SkScreenSettings_hpp

#include <SkScreen.hpp>

namespace SkUI {

    class tScreenSettings : public tScreen {
    protected:
        void onLoad() override;
    private:
        void ConnectChecks();
        void ConnectRadios();
        void ConnectSwitches();
        void ConnectToggles();
        void ConnectSlider();
        void ConnectNavigation();
    public:
        /// @param[in] sXmlDir Directory that contains shell.xml
        tScreenSettings(const tString& sXmlDir);
    };

}

#endif
