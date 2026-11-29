//
//  SkImage.hpp
//  SkUI
//
//  Created by stephane allez on 07/03/2023.
//

#ifndef SkImage_hpp
#define SkImage_hpp


#include "SkWidget.hpp"
#include "SkWindow.hpp"

#include <SkTypes.hpp>
#include <SkClass.hpp>

using namespace SkRoot;

namespace SkUI {

    class tImage : public tWidget {
    protected:
        virtual tString InternalClass() override;
    private:
        tString        m_Name;
      
    public:
        tImage();
        tImage(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable);

        virtual ~tImage();

        void Name(tString sName);
        tString  Name();

        void onInit();

        virtual void onPaint(SkCanvas* sCanvas) override;

        virtual void onTimer() override;
    };



} // end of namespace SkUI


#endif /* SkImage_hpp */
