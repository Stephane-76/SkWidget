//=============================================================================
// SkScreenHome.hpp
// Home screen of SkExample: buttons, fields and lists (xml/shell.xml, screen Home).
//=============================================================================
#ifndef SkScreenHome_hpp
#define SkScreenHome_hpp

#include <SkScreen.hpp>

namespace SkUI {

    class tScreenHome : public tScreen {
    protected:
        void onLoad() override;
    private:
        void ConnectCalendar();
        void ConnectToolList();
        void ConnectSceneTree();
        void ConnectMenuButton();
        void ConnectComboBox();
        void ConnectSideMenu();
        void ConnectColorPicker();
        void ConnectClock();
        void ConnectModal();
        void ConnectDatePopup();
        void ConnectNavigation();
        void ConnectDisabled();
    public:
        /// @param[in] sXmlDir Directory that contains shell.xml
        tScreenHome(const tString& sXmlDir);
    };

}

#endif
