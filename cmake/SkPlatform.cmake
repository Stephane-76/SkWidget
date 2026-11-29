# Platform flags for one configure. SK_PLATFORM is xcode, unix, windows or wasm.
# Four platforms means four configures: the compiler is chosen before this file runs.

set(SK_ROOT "${CMAKE_SOURCE_DIR}")
set(SK_THIRD_PARTY "${SK_ROOT}/third-party")
set(SK_SKIA_DIR "${SK_ROOT}/third-party/skia" CACHE PATH "Skia checkout (see README.md)")

if(NOT EXISTS "${SK_SKIA_DIR}/include/core/SkTypes.h")
	message(FATAL_ERROR
		"Skia headers not found in ${SK_SKIA_DIR}. "
		"Clone Skia there and build it with cmake/skia/buildSkia.sh (see README.md).")
endif()

set(SK_OUTPUT "${SK_ROOT}/${SK_PLATFORM}")
# wasm64 uses its own tree so wasm32 and wasm64 libraries are never mixed.
if(SK_PLATFORM STREQUAL "wasm" AND DEFINED SK_WASM_OUTPUT_SUBDIR AND NOT SK_WASM_OUTPUT_SUBDIR STREQUAL "")
	set(SK_OUTPUT "${SK_ROOT}/${SK_WASM_OUTPUT_SUBDIR}")
endif()

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${SK_OUTPUT}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${SK_OUTPUT}/lib")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${SK_OUTPUT}/bin")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(SK_PLATFORM STREQUAL "xcode")
	set(CMAKE_OBJCXX_STANDARD 20)
	set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
endif()

if(SK_PLATFORM STREQUAL "windows")
	# /W1: Skia headers are noisy at /W3. /FS: one PDB when MSBuild runs several cl.exe.
	add_compile_options(/W1 /FS)
elseif(SK_PLATFORM STREQUAL "unix")
	add_compile_options(-Wall)
elseif(SK_PLATFORM STREQUAL "xcode")
	add_compile_options(-Wall)
elseif(SK_PLATFORM STREQUAL "wasm")
	include("${CMAKE_CURRENT_LIST_DIR}/SkWasmCompil.cmake")
	# Same sk_sp ABI as third-party/skia/out/canvaskit_wasm (is_trivial_abi = true).
	add_compile_definitions("SK_TRIVIAL_ABI=[[clang::trivial_abi]]")
	add_compile_options(-Wall)
	if(SK_WASM_RELEASE)
		add_compile_definitions(SK_RELEASE)
		add_compile_options(-O2)
	else()
		add_compile_definitions(SK_SKER_DEBUG)
		get_filename_component(SK_ROOT_ABS "${SK_ROOT}" REALPATH)
		add_compile_options(-g2 -O0
			"-ffile-prefix-map=${SK_ROOT_ABS}/="
			"-fdebug-compilation-dir=${SK_ROOT_ABS}")
	endif()
endif()

# Optimized Skia tree. macOS and Linux use the non-official Viewer build so the
# window tools exist. Windows uses the official Release build (sk_app.lib, window.lib).
if(SK_PLATFORM STREQUAL "windows")
	set(SK_SKIA_DEBUG_DIR "Debug")
	set(SK_SKIA_RELEASE_DIR "Release")
elseif(SK_PLATFORM STREQUAL "xcode" OR SK_PLATFORM STREQUAL "unix")
	set(SK_SKIA_DEBUG_DIR "Debug")
	set(SK_SKIA_RELEASE_DIR "Viewer")
endif()

message(STATUS "SkWidget: platform=${SK_PLATFORM} output=${SK_OUTPUT}")
