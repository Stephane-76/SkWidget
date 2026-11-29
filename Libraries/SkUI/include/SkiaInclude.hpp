//=============================================================================
// SKiaInclude (for include all skia files)
//=============================================================================
#ifndef SKiaInclude_hpp
#define SKiaInclude_hpp

#define NOMINMAX

// The browser Skia (third-party/skia/out/canvaskit_wasm) is built with
// is_trivial_abi = true: sk_sp is passed in registers there. Our objects must
// agree or every sk_sp crossing the library boundary is garbage. The wasm
// CMake files define it too; this covers a unit that includes Skia first.
#if defined(__EMSCRIPTEN__) && !defined(SK_TRIVIAL_ABI)
#define SK_TRIVIAL_ABI [[clang::trivial_abi]]
#endif

#include <include/core/SkTypes.h>

// This Skia static library is built with is_trivial_abi off, so sk_sp is
// returned through a hidden pointer. Forcing [[clang::trivial_abi]] here makes
// callers pass a garbage pointer and crash inside SkFontMgr_New_CoreText.

#define SK_GL 1
// The Skia window tools were built with Ganesh. DisplayParams then contains a
// GrContextOptions member. Omitting SK_GANESH here drops that member, so the
// window reads a zero minimum SDF font size and aborts on the first paint.
#define SK_GANESH 1

#define SK_SUPPORT_GPU 1

#ifdef __APPLE__
    #define SK_BUILD_FOR_MAC
#endif

// Checks to make sure the SkUserConfig options do not conflict.
 // Post SkUserConfig.h checks and such.
 #if !defined(SK_DEBUG) && !defined(SK_RELEASE)
     #ifdef NDEBUG
         #define SK_RELEASE
     #else
         #define SK_DEBUG
     #endif
 #endif

 #if defined(SK_DEBUG) && defined(SK_RELEASE)
 #error "cannot define both SK_DEBUG and SK_RELEASE"
 #elif !defined(SK_DEBUG) && !defined(SK_RELEASE)
 #error "must define either SK_DEBUG or SK_RELEASE"
 #endif
 
#include "gm/gm.h"
#include "include/core/SkRefCnt.h"
#include "include/core/SkPoint.h"
#include "include/core/SkRect.h"
#include "include/core/SkPaint.h"
#include "include/core/SkStream.h"
#include "include/core/SkGraphics.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkColor.h"
#include "include/core/SkFont.h"
#include "include/core/SkFontTypes.h"
#include "include/core/SkTypeface.h"
#include "include/core/SkFontMetrics.h"
#include "include/core/SkFontMgr.h"
#include "include/core/SkShader.h"
#include "include/core/SkString.h"
#include "include/core/SkSurface.h"
#include "include/core/SkBitmap.h"
#include "include/core/SkPicture.h"
#include "include/core/SkRegion.h"
#include "include/core/SkTileMode.h"
#include "include/core/SkBlurTypes.h"
#include "include/core/SkMaskFilter.h"
#include "include/core/SkPathBuilder.h"
#include "include/core/SkPathEffect.h"
#include "include/core/SkVertices.h"
#include "include/core/SkPoint3.h"

#include "include/core/SkTileMode.h"
#include "include/core/SkRSXform.h"

#include "src/core/SkBlurMask.h"
#include "src/core/SkReadBuffer.h"
#include "src/core/SkWriteBuffer.h"
#include "src/core/SkOSFile.h"

#include "src/utils/SkOSPath.h"

#include "src/core/SkRandom.h"
#include "include/utils/SkShadowUtils.h"

#include "modules/skunicode/include/SkUnicode.h"
#include "modules/skshaper/include/SkShaper.h"

#include "modules/svg/include/SkSVGDOM.h"
#include "modules/svg/include/SkSVGNode.h"
#if defined(SK_ENABLE_SVG)
#include "modules/svg/include/SkSVGOpenTypeSVGDecoder.h"
#endif


#include "include/effects/SkGradient.h"

#include "include/effects/Sk1DPathEffect.h"
#include "include/effects/Sk2DPathEffect.h"
#include "include/effects/SkCornerPathEffect.h"
#include "include/effects/SkDashPathEffect.h"
#include "include/effects/SkDiscretePathEffect.h"


#include "tools/Resources.h"
#include "tools/ToolUtils.h"

#include <tools/sk_app/Application.h>
#include <tools/sk_app/Window.h>
#include "tools/window/WindowContext.h"
#include <tools/skui/ModifierKey.h>

#include "tools/window/DisplayParams.h"


#endif
