//
//  SkImage.cpp
//  SkUI
//
//  Created by stephane allez on 07/03/2023.
//

#include "../include/SkImage.hpp"

namespace SkUI {

    tImage::tImage() : tWidget(),
            m_Name() {}

    tImage::tImage(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) :
            SkUI::tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable),
            m_Name() {}

    tImage::~tImage() {}

    tString tImage::InternalClass() { return("Image"); }

    void tImage::Name(tString sName) { m_Name=sName; }
    tString  tImage::Name() { return(m_Name); }

        
    void tImage::onPaint(SkCanvas * sCanvas) {
        tWidget::onPaint(sCanvas);
        if (m_Name != "") {
            SkRect wRect = PaddingRect();
            tResourceRoot* wResourceRoot = Window()->ResourceRoot();
            wResourceRoot->PaintImage(m_Name, sCanvas, wRect);
        }

    }

    void tImage::onTimer() {
            Invalidate();
        }
}; // end of name space SkUI
