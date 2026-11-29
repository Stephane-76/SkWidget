//=============================================================================
// SkDesignStyle.hpp
// The styles of SkDesigner: css/app.css (the designer itself) followed by the
// CSS of the design, which the user writes in the Styles panel. Both are built
// again at run time.
//=============================================================================
#ifndef SkDesignStyle_hpp
#define SkDesignStyle_hpp

#include <SkWindow.hpp>

namespace SkUI {

    /// @brief Read css/app.css, add the text of the Styles panel, and make both the styles of
    /// the window. Used at start, by Command+R and by Apply. On failure the window keeps
    /// the styles it had.
    /// @param[out] sError explanation when false is returned
    tBool ApplyStyles(tWindow* sWindow, tString& sError);

    /// @brief The CSS of the design: the text of the Styles panel, with "\n" line ends.
    tString DesignCssText(tWindow* sWindow);

    /// @brief The CSS a new document starts with: the "#Root" rule (page background, ink, font).
    /// In the designer "#Root" styles the Design widget, the page of the application.
    tString DefaultDesignCss();

    /// @brief False when the Styles panel is empty or holds only blanks.
    tBool HasDesignCss(tWindow* sWindow);

    /// @brief Put a CSS text in the Styles panel and apply it. The panel keeps the text
    /// even when it is not valid, so the user can correct it.
    tBool SetDesignCss(tWindow* sWindow, const tString& sCss, tString& sError);

    /// @brief Make a CSS text the CSS of the design (the text of the Styles panel), apply it,
    /// and show the result in the status bar: "Styles applied" or the error. The rule editor
    /// writes through this. On an error the text stays so the user can correct it.
    void CommitDesignCss(tWindow* sWindow, const tString& sCss);

    /// @brief Put a CSS text in the Styles panel without applying it, like typing in the text
    /// view. The styles and the undo history change only on Apply (or Command+R), which
    /// records one undo step from the last applied text to this one.
    void StageDesignCss(tWindow* sWindow, const tString& sCss);

    /// @brief Fill the Page view of the Styles panel (toggle "Page") with the text of the shown
    /// page and its title. sCapture stores the editor into the page it currently shows before
    /// that. Text typed on a page stays on that page.
    void ShowPageStyle(tWindow* sWindow, tBool sCapture = true);

    /// @brief Store the Page editor into the shown page when the editor still shows that page.
    void CapturePageDraft(tWindow* sWindow);

    /// @brief Open the Styles panel on the Page editor. Used when a page CSS did not compile.
    void RevealPageStyle(tWindow* sWindow);

    /// @brief The Page editor no longer belongs to a page. Called when every page is freed.
    void ReleasePageEditor();

    /// @brief A page was removed at sIndex. The editor follows the pages that shifted down.
    void NoteDesignPageRemoved(tInt sIndex);

    /// @brief True when the keyboard focus is in the Styles panel, the text view or the rule
    /// fields. Delete and undo are then text edits, not commands on the page.
    tBool FocusInStylePane(tWindow* sWindow);

    /// @brief Command+R, the Apply button and the Styles toggle.
    void ConnectStyleCommands(tWindow* sWindow);

}

#endif
