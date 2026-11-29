//=============================================================================
// SkWindowWasm.cpp
/**
 * @page SkWindowWasm
 * @par
 * @par Browser back-end of tWindow.
 *
 * There is no sk_app window in WebAssembly. The page owns a <canvas>; this
 * file binds a WebGL context on it, wraps the default framebuffer in a Ganesh
 * SkSurface and runs the frame loop on requestAnimationFrame. The page calls
 * the exported SkUI_* functions (see HTML/skui-host.js) to start the window
 * and to forward resize, pointer and keyboard events. Coordinates are device
 * pixels of the canvas, the same space the native back-ends use.
 *
 * Files (CSS, XML, SVG, fonts) are read from the Emscripten memory file
 * system: the page writes them there before SkUI_Start, so the regular
 * loading code (tFile, std::filesystem) works unchanged.
 */
//=============================================================================
#if defined(__EMSCRIPTEN__)

#include "../include/SkWindow.hpp"

#include <emscripten.h>
#include <emscripten/html5.h>

#include <GLES3/gl3.h>

#include <cstring>

#include "include/gpu/ganesh/GrBackendSurface.h"
#include "include/gpu/ganesh/GrDirectContext.h"
#include "include/gpu/ganesh/SkSurfaceGanesh.h"
#include "include/gpu/ganesh/gl/GrGLBackendSurface.h"
#include "include/gpu/ganesh/gl/GrGLDirectContext.h"
#include "include/gpu/ganesh/gl/GrGLInterface.h"
#include "include/gpu/ganesh/gl/GrGLMakeWebGLInterface.h"
#include "include/gpu/ganesh/gl/GrGLTypes.h"
#include "include/ports/SkFontMgr_data.h"

#include <cctype>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <vector>

namespace SkUI {

namespace {

    // GL_RGBA8: the format of the WebGL default framebuffer.
    constexpr GrGLenum kFramebufferFormat = 0x8058;
    constexpr int kStencilBits = 8;

    struct tWasmHost {
        tWindow*                        m_Window = nullptr;
        tString                         m_Canvas;         // CSS selector, "#skui"
        EMSCRIPTEN_WEBGL_CONTEXT_HANDLE m_Context = 0;
        sk_sp<GrDirectContext>          m_GrContext;
        sk_sp<SkSurface>                m_Surface;        // FBO 0, what the page shows
        sk_sp<SkSurface>                m_Scene;          // GPU texture the widgets paint into
        int                             m_Width = 0;      // device pixels
        int                             m_Height = 0;
        tBool                           m_PaintPending = false;
        tBool                           m_LoopRunning = false;
        // The browser dropped the WebGL context. GL objects are gone until it comes back.
        tBool                           m_ContextLost = false;
    };

    tWasmHost g_Host;

    // Fonts the page dropped in sDirectory (TTF/OTF/TTC). The browser has no
    // system fonts to offer, so the manager is built from these files only.
    sk_sp<SkFontMgr> MakeFontMgr(const tString& sDirectory) {
        std::vector<sk_sp<SkData>> wFonts;
        if (std::filesystem::is_directory(sDirectory)) {
            for (const auto& wEntry : std::filesystem::directory_iterator(sDirectory)) {
                if (!wEntry.is_regular_file()) {
                    continue;
                }
                tString wExtension = wEntry.path().extension().string();
                for (auto& wChar : wExtension) {
                    wChar = tChar(tolower(wChar));
                }
                if ((wExtension != ".ttf") && (wExtension != ".otf") && (wExtension != ".ttc")) {
                    continue;
                }
                sk_sp<SkData> wData = SkData::MakeFromFileName(wEntry.path().string().c_str());
                if (wData != nullptr) {
                    wFonts.push_back(wData);
                }
            }
        }
        if (wFonts.empty()) {
            std::cerr << "SkUI: no font file in " << sDirectory << ", text will not show" << std::endl;
            return SkFontMgr::RefEmpty();
        }
        return SkFontMgr_New_Custom_Data(SkSpan<sk_sp<SkData>>(wFonts.data(), wFonts.size()));
    }

    tBool CreateContext() {
        EmscriptenWebGLContextAttributes wAttributes;
        emscripten_webgl_init_context_attributes(&wAttributes);
        wAttributes.alpha = false;
        wAttributes.depth = false;
        // Ganesh clips with the stencil buffer and does its own anti-aliasing.
        wAttributes.stencil = true;
        wAttributes.antialias = false;
        wAttributes.premultipliedAlpha = true;
        // Material textures fill the GPU. Chrome then drops a buffer it is
        // allowed to discard, and the interface stays black while the 3D canvas,
        // which is redrawn every frame, does not. Keep this one.
        wAttributes.preserveDrawingBuffer = true;
        wAttributes.enableExtensionsByDefault = true;
        wAttributes.majorVersion = 2;
        wAttributes.minorVersion = 0;
        g_Host.m_Context = emscripten_webgl_create_context(g_Host.m_Canvas.c_str(), &wAttributes);
        if (g_Host.m_Context <= 0) {
            wAttributes.majorVersion = 1;
            g_Host.m_Context = emscripten_webgl_create_context(g_Host.m_Canvas.c_str(), &wAttributes);
        }
        if (g_Host.m_Context <= 0) {
            std::cerr << "SkUI: WebGL context failed on " << g_Host.m_Canvas << " (" << g_Host.m_Context << ")" << std::endl;
            return false;
        }
        emscripten_webgl_make_context_current(g_Host.m_Context);
        // Returning true calls preventDefault: without it the browser never restores the context,
        // and the interface stays on the last picture while the 3D canvas, which has its own
        // context, keeps drawing.
        emscripten_set_webglcontextlost_callback(g_Host.m_Canvas.c_str(), nullptr, false,
                [](int, const void*, void*) -> bool {
                    g_Host.m_ContextLost = true;
                    if (g_Host.m_GrContext != nullptr) {
                        g_Host.m_GrContext->abandonContext();
                    }
                    g_Host.m_Surface.reset();
                    g_Host.m_Scene.reset();
                    g_Host.m_GrContext.reset();
                    return true;
                });
        emscripten_set_webglcontextrestored_callback(g_Host.m_Canvas.c_str(), nullptr, false,
                [](int, const void*, void*) -> bool {
                    g_Host.m_ContextLost = false;
                    g_Host.m_Surface.reset();
                    g_Host.m_Scene.reset();
                    g_Host.m_GrContext.reset();
                    if (g_Host.m_Window != nullptr) {
                        g_Host.m_Window->Invalidate();
                    }
                    g_Host.m_PaintPending = true;
                    return true;
                });
        // Emscripten lists WEBGL_debug_renderer_info but does not enable it
        // (the name contains "debug"). Skia then reads the unmasked renderer
        // and Chrome, whose GL_RENDERER is only "WebKit WebGL", reports
        // INVALID_ENUM. Firefox already names the card in GL_RENDERER and
        // warns that this extension is deprecated, so it stays off there.
        const GLubyte* wRenderer = glGetString(GL_RENDERER);
        if ((wRenderer != nullptr) && (std::strstr(reinterpret_cast<const char*>(wRenderer), "WebKit") != nullptr)) {
            emscripten_webgl_enable_extension(g_Host.m_Context, "WEBGL_debug_renderer_info");
        }
        sk_sp<const GrGLInterface> wInterface = GrGLInterfaces::MakeWebGL();
        if (wInterface == nullptr) {
            std::cerr << "SkUI: GrGLInterface failed" << std::endl;
            return false;
        }
        g_Host.m_GrContext = GrDirectContexts::MakeGL(wInterface);
        if (g_Host.m_GrContext == nullptr) {
            std::cerr << "SkUI: GrDirectContext failed" << std::endl;
            return false;
        }
        return true;
    }

    // The default framebuffer (FBO 0) at the current canvas size.
    SkSurface* Surface() {
        if ((g_Host.m_Surface == nullptr) && (g_Host.m_GrContext != nullptr) && (g_Host.m_Width > 0) && (g_Host.m_Height > 0)) {
            GrGLFramebufferInfo wInfo;
            wInfo.fFBOID = 0;
            wInfo.fFormat = kFramebufferFormat;
            GrBackendRenderTarget wTarget = GrBackendRenderTargets::MakeGL(g_Host.m_Width, g_Host.m_Height, 0, kStencilBits, wInfo);
            SkSurfaceProps wProps(0, kRGB_H_SkPixelGeometry);
            g_Host.m_Surface = SkSurfaces::WrapBackendRenderTarget(g_Host.m_GrContext.get(), wTarget, kBottomLeft_GrSurfaceOrigin,
                                                                   kRGBA_8888_SkColorType, nullptr, &wProps);
            if (g_Host.m_Surface == nullptr) {
                std::cerr << "SkUI: SkSurface failed " << g_Host.m_Width << "x" << g_Host.m_Height << std::endl;
            }
        }
        return g_Host.m_Surface.get();
    }

    // Offscreen GPU surface at the canvas size. tWindow::onPaint repaints only
    // the invalidated rectangle, so it needs a target that keeps its pixels
    // between frames. The WebGL default framebuffer only does that with
    // preserveDrawingBuffer, which costs a copy per composite; a texture is
    // cheaper and each frame copies it in full to FBO 0.
    SkSurface* Scene() {
        if ((g_Host.m_Scene == nullptr) && (g_Host.m_GrContext != nullptr) && (g_Host.m_Width > 0) && (g_Host.m_Height > 0)) {
            SkImageInfo wInfo = SkImageInfo::Make(g_Host.m_Width, g_Host.m_Height, kRGBA_8888_SkColorType, kPremul_SkAlphaType);
            SkSurfaceProps wProps(0, kRGB_H_SkPixelGeometry);
            g_Host.m_Scene = SkSurfaces::RenderTarget(g_Host.m_GrContext.get(), skgpu::Budgeted::kNo, wInfo, 0,
                                                      kTopLeft_GrSurfaceOrigin, &wProps);
            if (g_Host.m_Scene == nullptr) {
                std::cerr << "SkUI: scene surface failed " << g_Host.m_Width << "x" << g_Host.m_Height << std::endl;
            } else {
                // New texture, undefined pixels: the next paint must cover it all.
                g_Host.m_Window->Invalidate();
                g_Host.m_PaintPending = true;
            }
        }
        return g_Host.m_Scene.get();
    }

    // One animation frame: timers and deferred work, then the paint if the
    // window asked for one (WasmRequestPaint from onIdle).
    void Frame() {
        if (g_Host.m_Window == nullptr) {
            return;
        }
        g_Host.m_Window->onIdle();
        // onIdle draws the 3D view and leaves that context current. Come back
        // here even when no widget changed: once material textures fill the GPU,
        // Chrome composites a discarded interface unless we copy it again.
        // A lost context has no GL objects left. Drawing would present black and
        // keep it, so wait until the browser restores the canvas.
        if (g_Host.m_ContextLost || emscripten_is_webgl_context_lost(g_Host.m_Context)) {
            g_Host.m_ContextLost = true;
            return;
        }
        if (emscripten_webgl_make_context_current(g_Host.m_Context) != EMSCRIPTEN_RESULT_SUCCESS) {
            return;
        }
        if ((g_Host.m_GrContext == nullptr) || g_Host.m_GrContext->abandoned()) {
            g_Host.m_Surface.reset();
            g_Host.m_Scene.reset();
            g_Host.m_GrContext.reset();
            sk_sp<const GrGLInterface> wInterface = GrGLInterfaces::MakeWebGL();
            g_Host.m_GrContext = (wInterface != nullptr) ? GrDirectContexts::MakeGL(wInterface) : nullptr;
            if (g_Host.m_GrContext == nullptr) {
                return;
            }
            g_Host.m_Window->Invalidate();
            g_Host.m_PaintPending = true;
        }
        // Filament's context was current. Switching back does not always restore the
        // GL state Skia still believes it set, so a paint after Run updates nothing
        // the page can see: clicks still change the scene, the widgets stay put.
        g_Host.m_GrContext->resetContext();
        tBool wPaint = g_Host.m_PaintPending;
        g_Host.m_PaintPending = false;
        const tBool wNewScene = (g_Host.m_Scene == nullptr);
        SkSurface* wSurface = Surface();
        SkSurface* wScene = Scene();
        if ((wSurface == nullptr) || (wScene == nullptr)) {
            return;
        }
        // Scene() just allocated an undefined texture and asked for a paint. That
        // request is for the next frame; blit this one only after the widgets are on it.
        if (wNewScene) {
            wPaint = true;
        }
        if (wPaint) {
            g_Host.m_Window->onPrePaint();
            g_Host.m_Window->onPaint(wScene);
        }
        SkCanvas* wCanvas = wSurface->getCanvas();
        wCanvas->save();
        wCanvas->resetMatrix();
        wScene->draw(wCanvas, 0, 0, SkSamplingOptions(), nullptr);
        wCanvas->restore();
        g_Host.m_GrContext->flushAndSubmit();
    }

    skui::ModifierKey Modifiers(int sModifiers) {
        // Same bits as skui::ModifierKey: 1 shift, 2 control, 4 alt, 8 meta.
        return skui::ModifierKey(sModifiers & 0x0F);
    }

    skui::InputState State(int sState) {
        switch (sState) {
        case 0:  return skui::InputState::kDown;
        case 1:  return skui::InputState::kUp;
        default: return skui::InputState::kMove;
        }
    }

    // DOM KeyboardEvent.key to skui::Key. Letters cover the editing shortcuts
    // sk_app reports on the desktop; everything else is text and goes to onChar.
    skui::Key KeyFromName(const char* sName) {
        struct tKeyName { const char* m_Name; skui::Key m_Key; };
        static const tKeyName kNames[] = {
            { "ArrowLeft",  skui::Key::kLeft },     { "ArrowRight", skui::Key::kRight },
            { "ArrowUp",    skui::Key::kUp },       { "ArrowDown",  skui::Key::kDown },
            { "Home",       skui::Key::kHome },     { "End",        skui::Key::kEnd },
            { "PageUp",     skui::Key::kPageUp },   { "PageDown",   skui::Key::kPageDown },
            { "Backspace",  skui::Key::kBack },     { "Delete",     skui::Key::kDelete },
            { "Enter",      skui::Key::kOK },       { "Tab",        skui::Key::kTab },
            { "Escape",     skui::Key::kEscape },   { "Shift",      skui::Key::kShift },
            { "Control",    skui::Key::kCtrl },     { "Alt",        skui::Key::kOption },
            { "Meta",       skui::Key::kSuper },
        };
        for (const tKeyName& wName : kNames) {
            if (strcmp(sName, wName.m_Name) == 0) {
                return wName.m_Key;
            }
        }
        if ((sName[0] != 0) && (sName[1] == 0)) {
            switch (tolower(sName[0])) {
            case 'a': return skui::Key::kA;
            case 'c': return skui::Key::kC;
            case 'v': return skui::Key::kV;
            case 'x': return skui::Key::kX;
            case 'y': return skui::Key::kY;
            case 'z': return skui::Key::kZ;
            case '0': return skui::Key::k0;
            case '1': return skui::Key::k1;
            case '2': return skui::Key::k2;
            case '3': return skui::Key::k3;
            case '4': return skui::Key::k4;
            case '5': return skui::Key::k5;
            case '6': return skui::Key::k6;
            case '7': return skui::Key::k7;
            case '8': return skui::Key::k8;
            case '9': return skui::Key::k9;
            default: break;
            }
        }
        return skui::Key::kNONE;
    }

} // namespace

    void WasmRequestPaint() {
        g_Host.m_PaintPending = true;
    }

} // namespace SkUI

using namespace SkUI;

extern "C" {

    // Creates the window on the canvas named by sCanvas (a CSS selector) and
    // starts the frame loop. sFontDirectory holds the font files the page
    // preloaded. sWidth/sHeight are device pixels, sZoom the UI scale
    // (devicePixelRatio keeps a CSS pixel of the style sheet one CSS pixel on
    // screen). Returns 1 on success.
    EMSCRIPTEN_KEEPALIVE int SkUI_Start(const char* sCanvas, const char* sFontDirectory, int sWidth, int sHeight, float sZoom) {
        if (g_Host.m_Window != nullptr) {
            return 1;
        }
        g_Host.m_Canvas = sCanvas;
        g_Host.m_Width = sWidth;
        g_Host.m_Height = sHeight;
        if (!CreateContext()) {
            return 0;
        }
        tWindow* wWindow = new tWindow(0, nullptr, nullptr);
        g_Host.m_Window = wWindow;
        wWindow->FontMgr(MakeFontMgr(sFontDirectory));
        if (sZoom > 0) {
            wWindow->Zoom(sZoom);
        }
        wWindow->onResize(sWidth, sHeight);
        // What onAttach does for a native window: load the application.
        wWindow->onAttach(nullptr);
        wWindow->onBackendCreated();
        wWindow->Invalidate();
        if (!g_Host.m_LoopRunning) {
            g_Host.m_LoopRunning = true;
            // 0 fps = requestAnimationFrame. Returns to the caller.
            emscripten_set_main_loop(Frame, 0, false);
        }
        return 1;
    }

    // New backing-store size of the canvas (device pixels).
    EMSCRIPTEN_KEEPALIVE void SkUI_Resize(int sWidth, int sHeight) {
        if ((sWidth == g_Host.m_Width) && (sHeight == g_Host.m_Height)) {
            return;
        }
        g_Host.m_Width = sWidth;
        g_Host.m_Height = sHeight;
        g_Host.m_Surface.reset();
        g_Host.m_Scene.reset();
        if (g_Host.m_Window != nullptr) {
            g_Host.m_Window->onResize(sWidth, sHeight);
            g_Host.m_Window->Invalidate();
        }
    }

    EMSCRIPTEN_KEEPALIVE void SkUI_Zoom(float sZoom) {
        if ((g_Host.m_Window != nullptr) && (sZoom > 0)) {
            g_Host.m_Window->Zoom(sZoom);
        }
    }

    // sState: 0 down, 1 up, 2 move. sButtons: PointerEvent.buttons.
    EMSCRIPTEN_KEEPALIVE int SkUI_Mouse(int sState, int sX, int sY, int sButtons, int sModifiers) {
        if (g_Host.m_Window == nullptr) {
            return 0;
        }
        g_WasmInput.m_LeftHeld = (sButtons & 1) != 0;
        return g_Host.m_Window->onMouse(sX, sY, State(sState), Modifiers(sModifiers)) ? 1 : 0;
    }

    // Deltas keep the DOM sign: positive scrolls a tScrollView down, which is
    // what ScrollAxis does with a positive delta. sPixels: 1 for pixel deltas
    // (trackpad), 0 for notches.
    EMSCRIPTEN_KEEPALIVE int SkUI_Wheel(float sDeltaX, float sDeltaY, int sX, int sY, int sPixels, int sModifiers) {
        if (g_Host.m_Window == nullptr) {
            return 0;
        }
        g_WasmInput.m_WheelDeltaX = sDeltaX;
        g_WasmInput.m_WheelDeltaY = sDeltaY;
        g_WasmInput.m_WheelPixels = sPixels != 0;
        g_WasmInput.m_WheelReady = true;
        tBool wResult = g_Host.m_Window->onMouseWheel(sDeltaY, sX, sY, Modifiers(sModifiers));
        g_WasmInput.m_WheelReady = false;
        return wResult ? 1 : 0;
    }

    // sName: KeyboardEvent.key. sState: 0 down, 1 up. Returns 1 when the key
    // has a meaning for the window (the page then prevents the default).
    EMSCRIPTEN_KEEPALIVE int SkUI_Key(const char* sName, int sState, int sModifiers) {
        if (g_Host.m_Window == nullptr) {
            return 0;
        }
        skui::Key wKey = KeyFromName(sName);
        if (wKey == skui::Key::kNONE) {
            return 0;
        }
        return g_Host.m_Window->onKey(wKey, State(sState), Modifiers(sModifiers)) ? 1 : 0;
    }

    // Text input, one code point at a time.
    EMSCRIPTEN_KEEPALIVE int SkUI_Char(unsigned int sCodePoint, int sModifiers) {
        if (g_Host.m_Window == nullptr) {
            return 0;
        }
        return g_Host.m_Window->onChar(SkUnichar(sCodePoint), Modifiers(sModifiers)) ? 1 : 0;
    }

} // extern "C"

#endif // __EMSCRIPTEN__
