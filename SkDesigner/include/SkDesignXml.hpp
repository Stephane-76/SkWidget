//=============================================================================
// SkDesignXml.hpp
// The designed document as an XML document, in the same format as xml/shell.xml:
// a <Window> whose children are the widgets of the page. An application reads
// the file with tWidgetFactory::ReadXml.
// A document with several pages (see SkDesignPages.hpp), or one page that was
// named, has a <screen id="..."> for each page instead, with an optional <style>
// of its own. An application reads it with tScreenManager::AddXml.
//=============================================================================
#ifndef SkDesignXml_hpp
#define SkDesignXml_hpp

#include <SkWindow.hpp>

namespace SkUI {

    /// @brief The XML tag of a widget of the palette ("button", "widget"...).
    tString DesignTagOf(tWidget* sWidget);

    /// @brief Write the widgets of the page. A property is written only when it
    /// differs from a new widget of the same tag. The CSS of the design, when there
    /// is some, is a <style> element before the widgets.
    /// @return the XML text, or an empty text when the window has no page
    tString DesignToXml(tWindow* sWindow);

    /// @brief Replace the page with the widgets of an XML document, and the CSS of the
    /// design with its <style> element. The undo history is dropped. A document that
    /// cannot be read leaves the page as it was.
    /// @param[out] sWarning when not null, receives the CSS error if the style is not valid.
    /// The page is still opened and the Styles panel shows the text to correct.
    /// @return false when the text is not a readable design
    tBool DesignFromXml(tWindow* sWindow, const tString& sXml, tString* sWarning = nullptr);

    /// @brief Start a new document: an empty page, the default CSS (the "#Root" rule) and no
    /// undo history. Also used at start.
    /// @return false when the window has no page
    tBool DesignNew(tWindow* sWindow);

    /// @brief Fill the XML tab with DesignToXml when that tab is showing, and rebuild the
    /// document tree when the Tree tab is showing. No-op for a tab that is hidden.
    void RefreshDesignXml(tWindow* sWindow);

    /// @brief Highlight sWidget in the document tree, or the current page when it is null.
    /// No-op when the Tree tab is hidden, or while the tree is handling a click of its own.
    void SyncDesignTree(tWindow* sWindow, tWidget* sWidget);

    /// @brief The box under the document tree: the margin, border and padding of sWidget,
    /// and the computed properties. Null clears it.
    void RefreshBoxModel(tWindow* sWindow, tWidget* sWidget);

    /// @brief The XML tab and the document tree: show the document, and keep the XML view
    /// from being edited. A click in the tree shows that page and selects that widget.
    void ConnectXmlView(tWindow* sWindow);

}

#endif
