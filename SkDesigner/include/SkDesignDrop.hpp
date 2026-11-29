//=============================================================================
// SkDesignDrop.hpp
// The palette, drag and drop of new widgets, and the move of placed widgets.
//=============================================================================
#ifndef SkDesignDrop_hpp
#define SkDesignDrop_hpp

#include <SkWindow.hpp>

namespace SkUI {

    /// @brief Selecting a palette row names the widget type.
    void ConnectPalette(tWindow* sWindow);

    /// @brief The palette is a drag source. The page and its frame accept the drop.
    void ConnectDrag(tWindow* sWindow);

    /// @brief Draw the image of each palette row.
    void ConnectItemPaint(tWindow* sWindow);

    /// @brief Make a widget behave as a widget of the page: draggable, and a drop
    /// target when its tag is a container. Used for a new drop and for a loaded page.
    /// @param[in] sTag the XML tag of the widget ("button", "widget"...)
    void ArmPlacedWidget(tWidget* sWidget, const tString& sTag);

    /// @brief True when sInner is sOuter or a widget inside it.
    tBool WidgetInside(tWidget* sOuter, tWidget* sInner);

    /// @brief Index of the child in its parent, or -1.
    tInt ChildSlot(tWidget* sParent, tWidget* sChild);

}

#endif
