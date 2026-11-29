//=============================================================================
// SkScreenLayout.hpp
// Layout screen of SkExample: docked panes resized by splitters (xml/shell.xml, screen Layout).
//=============================================================================
#ifndef SkScreenLayout_hpp
#define SkScreenLayout_hpp

#include <SkScreen.hpp>

namespace SkUI {

    class tScreenLayout : public tScreen {
    protected:
        void onLoad() override;
    private:
        void ConnectSplitters();
        void ConnectFiles();
        void ConnectTabs();
        void ConnectFontBar();
    public:
        /// @param[in] sXmlDir Directory that contains shell.xml
        tScreenLayout(const tString& sXmlDir);
    };

}

#endif
