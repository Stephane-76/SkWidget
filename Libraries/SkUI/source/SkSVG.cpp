#include "../include/SkSVG.hpp"
#include "../include/SkWindow.hpp"

#define USE_PATH
namespace SkUI {

    tSVG::tSVG() : tWidget(),
            m_Name() {}

    tSVG::tSVG(tString sId, tDisplay sDisplay, tUnitCss sUnitX, tUnitCss sUnitY, tUnitCss sUnitWidt, tUnitCss sUnitHeight, bool sFocusable) :
            SkUI::tWidget(sId, sDisplay, sUnitX, sUnitY, sUnitWidt, sUnitHeight, sFocusable),
            m_Name() {}

    tSVG::~tSVG() {}

    tString tSVG::InternalClass() { return("svg"); }

    void tSVG::ReadSvg(tXmlNode* sNode) {
        tString wKey = sNode->AttributeString("svg");
        if (wKey != "") {
            Name(wKey);
        }
    }

    void tSVG::Name(tString sName) { m_Name = sName; }
    tString tSVG::Name() { return(m_Name); }
        
    void tSVG::onPaint(SkCanvas * sCanvas) {
        tWidget::onPaint(sCanvas);
        if (m_Name != "") {
            SkRect wRect = PaddingRect();
            tResourceRoot* wResourceRoot = Window()->ResourceRoot();
            wResourceRoot->PaintSvg(m_Name, sCanvas, wRect);
        }

    }

    void tSVG::onTimer() {
            InvalidateSelf();
        }
}; // end of name space SkUI
