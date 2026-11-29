# Link one application to the SkWidget static libraries and to the Skia build
# selected by SK_PLATFORM. Skia itself is not a CMake target in this repository.

# debug_or_release(rel) expands to the Debug tree or the optimized tree.
function(sk_skia_file out_var relative)
	set(${out_var}
		"$<$<CONFIG:Debug>:${SK_SKIA_DIR}/out/${SK_SKIA_DEBUG_DIR}/${relative}>"
		"$<$<NOT:$<CONFIG:Debug>>:${SK_SKIA_DIR}/out/${SK_SKIA_RELEASE_DIR}/${relative}>"
		PARENT_SCOPE)
endfunction()

function(sk_skia_files out_var)
	set(_files "")
	foreach(_relative IN LISTS ARGN)
		sk_skia_file(_one "${_relative}")
		list(APPEND _files ${_one})
	endforeach()
	set(${out_var} "${_files}" PARENT_SCOPE)
endfunction()

# Shared static libraries. Names differ: libskia.a on macOS and Linux, skia.lib on Windows.
function(sk_link_skia_archives target prefix)
	set(_names
		skia svg skshaper skunicode_core skunicode_icu icu harfbuzz png jpeg webp expat zlib)
	set(_files "")
	foreach(_name IN LISTS _names)
		sk_skia_file(_one "${prefix}${_name}${CMAKE_STATIC_LIBRARY_SUFFIX}")
		list(APPEND _files ${_one})
	endforeach()
	target_link_libraries(${target} PRIVATE ${_files})
endfunction()

function(sk_link_apple_tools target)
	set(_objects
		obj/tools/sk_app/sk_app.CommandSet.o
		obj/tools/fonts/tool_utils.FontToolUtils.o
		obj/tools/fonts/tool_utils.TestFontMgr.o
		obj/tools/fonts/tool_utils.TestTypeface.o
		obj/tools/fonts/tool_utils.TestSVGTypeface.o
		obj/tools/flags/flags.CommandLineFlags.o
		obj/tools/tool_utils.Resources.o
		obj/tools/window/libwindow.GLWindowContext.o
		obj/tools/sk_app/sk_app.Window.o
		obj/tools/window/libwindow.WindowContext.o
		obj/tools/sk_app/mac/sk_app.main_mac.o
		obj/tools/window/mac/libwindow.GaneshGLWindowContext_mac.o
		obj/tools/sk_app/mac/sk_app.Window_mac.o
		obj/tools/window/mac/libwindow.RasterWindowContext_mac.o)
	sk_skia_files(_files ${_objects})
	target_link_libraries(${target} PRIVATE ${_files})
	target_link_libraries(${target} PRIVATE
		"-framework AVFoundation"
		"-framework CoreGraphics"
		"-framework CoreText"
		"-framework Foundation"
		"-framework CoreMotion"
		"-framework MediaPlayer"
		"-framework QuartzCore"
		"-framework Carbon"
		"-framework OpenGL"
		"-framework Cocoa"
		"-framework UniformTypeIdentifiers")
endfunction()

function(sk_link_unix_tools target)
	set(_objects
		obj/tools/sk_app/sk_app.CommandSet.o
		obj/tools/fonts/tool_utils.FontToolUtils.o
		obj/tools/fonts/tool_utils.TestFontMgr.o
		obj/tools/fonts/tool_utils.TestTypeface.o
		obj/tools/fonts/tool_utils.TestSVGTypeface.o
		obj/tools/flags/flags.CommandLineFlags.o
		obj/tools/tool_utils.Resources.o
		obj/tools/window/libwindow.GLWindowContext.o
		obj/tools/sk_app/sk_app.Window.o
		obj/tools/window/libwindow.WindowContext.o
		obj/tools/sk_app/unix/sk_app.main_unix.o
		obj/tools/sk_app/unix/sk_app.Window_unix.o
		obj/tools/sk_app/unix/sk_app.keysym2ucs.o
		obj/tools/window/unix/libwindow.GaneshGLWindowContext_unix.o
		obj/tools/window/unix/libwindow.RasterWindowContext_unix.o)
	sk_skia_files(_files ${_objects})
	target_link_libraries(${target} PRIVATE ${_files})
	find_package(Threads REQUIRED)
	find_package(X11 REQUIRED)
	find_package(OpenGL REQUIRED)
	target_link_libraries(${target} PRIVATE Threads::Threads X11::X11 OpenGL::GL ${CMAKE_DL_LIBS})
endfunction()

function(sk_link_windows_skia target)
	# Skia ships sk_app and window as libraries on Windows. SkUI is linked before
	# Skia: the other order breaks SkRefCnt in Release.
	set(_libs skia sk_app window svg skshaper skunicode_icu skunicode_core icu)
	set(_files "")
	foreach(_name IN LISTS _libs)
		sk_skia_file(_one "${_name}.lib")
		list(APPEND _files ${_one})
	endforeach()
	target_link_libraries(${target} PRIVATE ${_files}
		Rpcrt4.lib Shlwapi.lib OpenGL32.lib glu32.lib)
	target_link_options(${target} PRIVATE
		"$<$<CONFIG:Debug>:/SUBSYSTEM:CONSOLE>"
		"$<$<NOT:$<CONFIG:Debug>>:/SUBSYSTEM:WINDOWS>"
		"/SAFESEH:NO")
endfunction()

function(sk_link_wasm_skia target export_name)
	set(_wasm "${SK_SKIA_DIR}/out/canvaskit_wasm")
	target_link_libraries(${target} PRIVATE
		${_wasm}/libsvg.a
		${_wasm}/libskresources.a
		${_wasm}/libskshaper.a
		${_wasm}/libskunicode_icu.a
		${_wasm}/libskunicode_core.a
		${_wasm}/libskia.a
		${_wasm}/libharfbuzz.a
		${_wasm}/libicu.a
		${_wasm}/libfreetype2.a
		${_wasm}/libexpat.a
		${_wasm}/libpng.a
		${_wasm}/libjpeg.a
		${_wasm}/libwebp.a
		${_wasm}/libwebp_sse41.a
		${_wasm}/libwuffs.a
		${_wasm}/libbrotli.a
		${_wasm}/libzlib.a
		${_wasm}/libskcms.a
		${_wasm}/liballocator_shim.a
		${_wasm}/liballocator_core.a
		${_wasm}/liballocator_base.a)
	if(SK_WASM_RELEASE)
		set(_mode "-O2 -sASSERTIONS=0")
	else()
		set(_mode "-g2 -sASSERTIONS=1")
	endif()
	# ES module. The page fills the memory file system before SkUI_Start.
	set_property(TARGET ${target} PROPERTY LINK_FLAGS "\
		${_mode} ${SK_WASM_MEM64_LINK_FLAGS} \
		--no-entry \
		-sWASM=1 \
		-sMODULARIZE=1 \
		-sEXPORT_ES6=1 \
		-sEXPORT_NAME=${export_name} \
		-sENVIRONMENT=web \
		-sUSE_WEBGL2=1 \
		-sMIN_WEBGL_VERSION=1 \
		-sMAX_WEBGL_VERSION=2 \
		-sFORCE_FILESYSTEM=1 \
		-sALLOW_MEMORY_GROWTH=1 \
		-sINITIAL_MEMORY=67108864 \
		-sSTACK_SIZE=4194304 \
		-sEXPORTED_RUNTIME_METHODS=FS,ccall,cwrap \
		-sEXPORTED_FUNCTIONS=_SkUI_Start,_SkUI_Resize,_SkUI_Zoom,_SkUI_Mouse,_SkUI_Wheel,_SkUI_Key,_SkUI_Char,_malloc,_free \
	")
endfunction()

# export_name is the Emscripten factory (createSkExample, createSkDesigner).
function(sk_link_app target export_name)
	# SkUI before SkWord before SkFormat before SkRoot, then Skia.
	target_link_libraries(${target} PRIVATE SkUI SkWord SkFormat SkRoot)
	if(SK_PLATFORM STREQUAL "xcode")
		sk_link_skia_archives(${target} "lib")
		sk_link_apple_tools(${target})
	elseif(SK_PLATFORM STREQUAL "unix")
		sk_link_skia_archives(${target} "lib")
		sk_link_unix_tools(${target})
	elseif(SK_PLATFORM STREQUAL "windows")
		sk_link_windows_skia(${target})
	elseif(SK_PLATFORM STREQUAL "wasm")
		sk_link_wasm_skia(${target} ${export_name})
	endif()
endfunction()
