//=============================================================================
// SkDesignPick.hpp
// The selection layer over the design page. It owns the selection, draws its
// frame and shows its properties in the inspector.
//=============================================================================
#ifndef SkDesignPick_hpp
#define SkDesignPick_hpp

#include <SkWidget.hpp>
#include <SkDelegateCss.hpp>

#include <chrono>

namespace SkUI {

    // Covers Surface. The mouse is kept only over Design, so the toolbar still
    // receives hover and clicks. The layer is not part of the designed page.
    class tDesignPick : public tWidget {
        tWidget* m_Selected;
        // Chrome of the selection. The rule is .selection in app.css.
        tDelegateCss m_Selection;
        // In-place editor for a widget that has a text property. Not part of the page.
        tWidget* m_Editor;
        tWidget* m_EditWidget;
        tString m_OldText;
        tString m_OldMinWidth;
        tString m_OldMinHeight;
        tWidget* m_ClickWidget;
        std::chrono::steady_clock::time_point m_ClickTime;
        // Enter commits. Escape, a click elsewhere, and focus loss cancel.
        tBool m_Enter;
        tBool m_Commit;
        tBool m_Closing;
        void ShowProperties(tWidget* sWidget);
        tBool HasTextProperty(tWidget* sWidget);
        void OpenTextEdit(tWidget* sWidget);
        void RequestClose(tBool sCommit);
        void CloseTextEdit();
    public:
        tDesignPick();

        /// @brief Select a widget of the page, or clear the selection with nullptr.
        void Select(tWidget* sWidget);
        tWidget* Selected();

        // Outside the page, let the toolbar and the hint take the pointer.
        tBool DelegateMouseEvent(SkScalar sX, SkScalar sY, skui::InputState sState, skui::ModifierKey sKey) override;
        tBool onMouseDown(SkScalar sX, SkScalar sY, skui::ModifierKey sKey) override;
        tBool onMouseUp(SkScalar sX, SkScalar sY, skui::ModifierKey sKey) override;
        void onPaint(SkCanvas* sCanvas) override;
        void onTimer() override;
        // Writes the text being typed, or puts the old text back. Save calls it
        // so a file is not written while the label is temporarily empty.
        void EndTextEdit(tBool sCommit);
    };

}

#endif
