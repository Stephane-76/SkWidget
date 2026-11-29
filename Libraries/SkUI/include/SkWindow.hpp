/*
* Copyright 2017 Google Inc.
*
* Use of this source code is governed by a BSD-style license that can be
* found in the LICENSE file.
*/

#ifndef SkWindow_hpp
#define SkWindow_hpp

#include "SkWidget.hpp"

#include <chrono>
#include "SkResourcePool.hpp"

#include <SkApplication.hpp>
#include <SkFormatRoot.hpp>
#include <SkWord.hpp>

using namespace sk_app;
using namespace SkFormat;
using namespace SkWord;
class SkSurface;


namespace SkUI {

    typedef std::chrono::time_point<std::chrono::system_clock> tChrono;
    typedef std::chrono::duration<double> tDuration;

    // Class Chrono for timer =================================================
    class tTimer : public tClass {
        private:
            tWidget* m_Widget;
            tDuration   m_Duration;
            tChrono     m_Current;
    public:
            tTimer(tWidget* sWidget, tDuration sDuration);
            tTimer(const tTimer& sChrono);
            ~tTimer();

            tWidget* Widget();

            void Duration(tDuration sDuration);

            void Clock();
    };

    typedef vector<tTimer*> tVectorTimer;

    
    class tScrollView;

    class tWindow : public sk_app::Application, sk_app::Window::Layer {
        protected:
            void updateTitle();

            // Skia element ===================================================
            sk_app::Window* fWindow;
            sk_app::Window::BackendType fBackendType;
        private:
            // Font Managment
            sk_sp<SkFontMgr> m_FontMgr;
        
            // Widget Root (Parent of all Widget ==============================
            tWidget*       m_Root;

            // Application & Format
            tApplication* m_Application;
            tFormatRoot*  m_FormatRoot;
            // The CSS texts of the last ReloadStyles that compiled.
            tVectorString m_StyleSources;

            // Widget Cursor == (Make Blinking cursor with timer (onIdle).....
            tWidget*       m_Cursor;

            //! Focus ========================================================
            tWidget*       m_Focus;

            tWidget*       m_FocusBeforeModal;

            //! KeyBoard =====================================================
            tBool           m_ShiftKey;
            tBool           m_ControlKey;
            // A command shortcut on the root already ran. The matching character is not text.
            tBool           m_EatShortcutChar;

            //! Speudo Class ==================================================
            tWidget*       m_Capture;
            tWidget*       m_Hover;
            // Press that may become a drag, then the drag itself.
            tWidget*       m_DragPress;
            SkScalar       m_DragPressX;
            SkScalar       m_DragPressY;
            // Pointer while a drag is active, in the same coordinates as onMouse.
            SkScalar       m_DragX;
            SkScalar       m_DragY;
            tBool          m_Dragging;
            tDrag          m_Drag;
            tWidget*       m_DropTarget;
            // Scroll view that owns the current touch or pen drag.
            tScrollView*   m_PanScroll;

            // Resources =================================================
            tResourceRoot  m_ResourceRoot;
        
             //! Invalidate =====================================================
            tBool           m_Invalidate;
            tBool           m_LiveResize;
            // True when the next paint must cover the whole window. A partial
            // paint keeps the previous frame and redraws only m_InvalidateRect.
            tBool           m_FullInvalidate;
            SkRect          m_InvalidateRect;
            // The swapped backbuffer does not keep the previous frame on macOS
            // or Windows. This raster copy does: only the dirty rect is
            // redrawn into it, then the whole picture is copied to the screen.
            // A GPU surface made from the window buffer is cleared outside a
            // clip, which presented a black frame once a second.
            sk_sp<SkSurface> m_Frame;
        
            //!! Timerl =======================================================
            tVectorTimer    m_VectorTimer;
    
            //!! Modal ========================================================
            tWidget::tStackWidget   m_StackModal;
            tWidget::tStackWidget   m_StackDeletedModal;

            //! Zoom for of all Windows
            SkScalar         m_Zoom;
            //! Backing scale of the screen the window is on (0 until first resize)
            SkScalar         m_BackingScale;

            //! Idle ( for count with ou process ) ============================
            tInt            m_Idle;

            void          (*m_OnClosing)();

            // Widget under the point that opted into dragging. A scroll bar does not.
            tWidget* DragSourceAt(SkScalar sX, SkScalar sY);
            // Deepest drop target that accepts m_Drag. Null when none does.
            tWidget* DropTargetAt(SkScalar sX, SkScalar sY);
            tBool BeginDrag();
            void MoveDrag(SkScalar sX, SkScalar sY);
            void FinishDrag(SkScalar sX, SkScalar sY);
            void PaintDropTarget(SkCanvas* sCanvas);
            // Preview drawn by the drag source, above the drop highlight.
            void PaintDrag(SkCanvas* sCanvas);
    public:
            tWindow(int argc, char** argv, void* platformData);
            ~tWindow() override;

            sk_sp<SkFontMgr> FontMgr();
            void FontMgr(sk_sp<SkFontMgr> sFontMgr);
        
            tWidget* Root();

            // Typed search from the root. Null when the id is missing or the widget is another class.
            template <class tType>
            tType* FindWidget(tString sId) {
                tWidget* wRoot = Root();
                if (wRoot == nullptr) {
                    return nullptr;
                }
                return dynamic_cast<tType*>(wRoot->Find(sId));
            }

            void Capture(tWidget* sCapture);
            tWidget* Capture();
            // A widget going away must not stay the source or the highlighted target.
            void ForgetDrag(tWidget* sWidget);
            // Drop timers, focus, and the caret when this widget, or one inside it, is deleted.
            void DetachWidget(tWidget* sWidget);
            // Mouse-up for a capture whose release never arrived, then drop it.
            void ReleaseStaleCapture(tInt sX, tInt sY, skui::ModifierKey sKey);

            tWidget* Modal();

            tBool IsChildrenModal(tWidget* sWidget);

            void Hover(tWidget* sHover);
            tWidget* Hover();

            // Pointer shape for the mouse at (sX, sY): the capture's, else the
            // widget under the pointer, walking up to the first ancestor with one.
            // A modal hides the shapes of the widgets behind it.
            void UpdateMouseCursor(tInt sX, tInt sY);

            void Focus(tWidget* sFocus);
            // True when sAncestor is above sWidget in the tree. Null widget is false.
            static tBool IsAncestor(tWidget* sAncestor, tWidget* sWidget);
            tWidget* Focus();

            tApplication* Application();
            tFormatRoot* FormatRoot();
            tResourceRoot* ResourceRoot();

            tBool OpenModal(tWidget* sModal);
            // Removes the current modal from the root. With sDelete the window
            // deletes it later; without, the caller keeps it (reusable <modal>).
            tBool CloseModal(tBool sDelete = true);

            //! Zoom
            void Zoom(SkScalar sZoom);
            SkScalar Zoom();

            // Content size in points. A height of 0 keeps the current height.
            void ContentSize(tInt sWidth, tInt sHeight);

            //! Invalidate Screen
            void Invalidate();
            void Invalidate(tWidget* sWidget);
        
            void InvalidateRect(SkRect sRect);
        
            void ResetIdle();

            // True while the user drags the window border. Painting skips the
            // per-widget bitmap and draws straight to the GPU frame.
            void LiveResize(tBool sLive);
            tBool LiveResize();
        
            //! KeyBoard 
            tBool ShiftKey();
            tBool ControlKey();

            void ShowCursor(tWidget* sParent, SkScalar sX, SkScalar sY, SkScalar sWidth, SkScalar sHeight);
            void MoveCursor(SkScalar sX, SkScalar sY, SkScalar sWidth, SkScalar sHeight);
            void HideCursor();

            // Runs at the start of the destructor, before the widget tree is deleted.
            void OnClosing(void (*sClosing)());

            // return value of 'true' means 'I have handled this event'
            void onBackendCreated() override;
            void onAttach(Window* window) override;
            bool onChar(SkUnichar sChar, skui::ModifierKey sKey)  override;
            bool onKey(skui::Key sKey, skui::InputState sState, skui::ModifierKey sModifierKey) override;
            bool onMouse(tInt sX, tInt sY, skui::InputState sState, skui::ModifierKey sModifierKey) override;
            bool onMouseWheel(tFloat sDelta, int x, int y, skui::ModifierKey sModifierKey) override;
            // Touch or pen drag. Begin hit-tests sX,sY. Later calls move that scroll view.
            tBool PanPointer(tInt sX, tInt sY, SkScalar sDx, SkScalar sDy, tBool sBegin, tBool sEnd);
            bool onTouch(intptr_t owner, skui::InputState, float x, float y) override;
            // Platform-detected gesture events
            bool onFling(skui::InputState state) override;
            bool onPinch(skui::InputState state, tFloat scale, float x, float y) override;
            void onUIStateChanged(const SkString& stateName, const SkString& stateValue) override;
            void onPrePaint() override;
            void onPaint(SkSurface*) override;
            void onResize(tInt sWidth, tInt sHeight) override;

            void onIdle() override;

            // Format Css =====================================================
            void ApplyFormat();

            /// @brief      Build every style again from CSS texts, then lay the window out
            ///             again. The texts replace all the rules: a later text wins over
            ///             an earlier one, as if the files were loaded in order. On a
            ///             syntax error the styles of the last good call come back.
            /// @param[in]  sSources CSS texts (the content of the files, not paths)
            /// @param[out] sError   explanation with line and column when false is returned
            /// @return     tBool    false if a text did not compile
            tBool ReloadStyles(const tVectorString& sSources, tString& sError);
                        
            // Timer ==========================================================
            void AddTimer(tWidget* sWidget, tDuration sDuration);
            void DeleteTimer(tWidget* sWidget);

            // Treatment of Singleton =========================================
            /// @brief      Return Singleton of SkWindow
            /// @return     SkWindow* 
            static tWindow* Instance();
    };

    extern  tWindow* StaticShareWindow;

#if defined(__EMSCRIPTEN__)
    // Browser back-end (SkWindowWasm.cpp). There is no sk_app window: the page
    // owns the <canvas> and forwards its events through the exported SkUI_*
    // functions. The sk_app-style callbacks do not carry everything a browser
    // event has, so the extras are left here right before the callback runs.
    struct tWasmInput {
        tBool    m_LeftHeld = false;     // pointer buttons bit 0, for LeftMouseHeld
        tBool    m_WheelReady = false;   // true between SkUI_Wheel and onMouseWheel
        SkScalar m_WheelDeltaX = 0;
        SkScalar m_WheelDeltaY = 0;
        tBool    m_WheelPixels = false;  // pixel deltas (trackpad) rather than notches
    };
    extern tWasmInput g_WasmInput;

    // onIdle found the window invalidated: paint on the next animation frame.
    void WasmRequestPaint();
#endif

#if defined(_WIN32)
    /// @brief Native menu bar built from a MenuBar widget. Each button that has a
    ///        menu becomes one menu. Choosing an item emits that button's MenuItemActivated.
    void InstallWindowsMenuBar(tWidget* sBar);
#endif

#if defined(__APPLE__)
    /// @brief Native menu bar built from a MenuBar widget. Each button that has a
    ///        menu becomes one menu. A menuapp fills the application menu, above Quit.
    ///        Choosing an item emits that button's MenuItemActivated.
    void InstallMacMenuBar(tWidget* sBar);
#endif

} // end of namespace

#endif
