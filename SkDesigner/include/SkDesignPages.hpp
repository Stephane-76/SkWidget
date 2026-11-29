//=============================================================================
// SkDesignPages.hpp
// The pages of a document. Design is the view of the current page: the widgets
// of the other pages wait, off the window, in a holder that belongs to their
// page. Switching moves the widgets between Design and the holders, and swaps
// the undo history, so each page has its own undo and redo.
//
// Ids are unique inside a page only: two pages may use the same ids.
//=============================================================================
#ifndef SkDesignPages_hpp
#define SkDesignPages_hpp

#include <SkWindow.hpp>

namespace SkUI {

    /// @brief The id a document starts with. A document that has only this page, and no
    /// CSS of its own for it, is written without <screen>, as before.
    const tChar* DesignDefaultPageId();

    /// @brief Number of pages (0 only between DesignPagesClear and the first DesignPageAppend).
    tInt DesignPageCount();
    /// @brief Index of the page shown in Design.
    tInt DesignPageIndex();
    /// @brief Id of a page. Empty when the index is out of range.
    tString DesignPageId(tInt sIndex);
    /// @brief CSS of a page last compiled with success, applied after the CSS of the design.
    /// Empty when the page has no stylesheet, or when its text failed to compile.
    tString DesignPageCss();
    tString DesignPageCss(tInt sIndex);
    /// @brief Replace the applied CSS of a page. The styles are not applied: call ApplyStyles.
    void SetDesignPageCss(tInt sIndex, const tString& sCss);
    /// @brief Text of the Page editor for a page, and the text written in its <style>.
    /// It can differ from DesignPageCss until Apply: typing does not compile.
    tString DesignPageText(tInt sIndex);
    /// @brief Replace the Page editor text of a page. The styles are not applied.
    void SetDesignPageText(tInt sIndex, const tString& sText);

    /// @brief The widget that holds the widgets of a page: Design for the current page, the
    /// holder of the page for the others. Null when the index is out of range.
    tWidget* DesignPageRoot(tWindow* sWindow, tInt sIndex);

    /// @brief Show another page. The selection is cleared and the undo history follows the page.
    /// The Page editor text of the page that leaves is kept. When the CSS of the page that
    /// arrives does not compile, that page is still shown, without its stylesheet, so it can
    /// be corrected. False when the index is out of range, or when the design CSS itself fails
    /// and the shown page is left as it was.
    tBool DesignPageSelect(tWindow* sWindow, tInt sIndex);
    /// @brief Add an empty page after the last one and show it. An empty id gets a free "PageN".
    /// @return false when the id is taken or not an XML name
    tBool DesignPageAdd(tWindow* sWindow, const tString& sId = tString());
    /// @brief Remove a page and its widgets, with its undo history. The last page stays.
    tBool DesignPageRemove(tWindow* sWindow, tInt sIndex);
    /// @brief Change the id of a page. False when the id is taken or not an XML name.
    tBool DesignPageRename(tWindow* sWindow, tInt sIndex, const tString& sId);

    /// @brief Free every page, every widget and every undo history. Design is left empty and
    /// there is no page: call DesignPageAppend next. Used by New and Open.
    void DesignPagesClear(tWindow* sWindow);
    /// @brief Add a page at the end. The first one is shown in Design. The widgets of the page
    /// go to the widget that is returned: add them there (AddChildren), then call
    /// DesignPagesFinish once all the pages are in.
    tWidget* DesignPageAppend(tWindow* sWindow, const tString& sId, const tString& sCss);
    /// @brief Lay the current page out and bring the page list up to date.
    void DesignPagesFinish(tWindow* sWindow);

    /// @brief Free the pages and their histories on close, while the window still owns Design.
    void ReleaseDesignPages();

    /// @brief The Pages tab: the list, the + and - buttons, and the name field.
    void ConnectPages(tWindow* sWindow);

}

#endif
