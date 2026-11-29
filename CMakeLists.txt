# One configure builds every library and both applications for one platform.
# Run it again with another compiler for another platform. See compilXcode.sh,
# compilUnix.sh, compilWindows.cmd and compilWasm.sh.
cmake_minimum_required(VERSION 3.16)

set(SK_PLATFORM "" CACHE STRING "xcode, unix, windows or wasm")
if(NOT SK_PLATFORM MATCHES "^(xcode|unix|windows|wasm)$")
	message(FATAL_ERROR
		"Set -DSK_PLATFORM to xcode, unix, windows or wasm.\n"
		"  Apple:   cmake -G Xcode -B build/xcode -DSK_PLATFORM=xcode\n"
		"  Linux:   cmake -G \"Unix Makefiles\" -B build/unix -DSK_PLATFORM=unix\n"
		"  Windows: cmake -G \"Visual Studio 17 2022\" -A x64 -B build/windows -DSK_PLATFORM=windows\n"
		"  Browser: cmake -G \"Unix Makefiles\" -B build/wasm -DSK_PLATFORM=wasm "
		"-DCMAKE_TOOLCHAIN_FILE=\$EMSDK/upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake")
endif()

# The MSVC runtime library must be chosen before project().
cmake_policy(SET CMP0091 NEW)
if(SK_PLATFORM STREQUAL "windows")
	if("$ENV{SKLINK}" STREQUAL "STATIC")
		set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
	else()
		set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
	endif()
endif()

if(SK_PLATFORM STREQUAL "xcode")
	set(CMAKE_OSX_DEPLOYMENT_TARGET "27.0" CACHE STRING "" FORCE)
endif()

project(SkWidget LANGUAGES CXX)

if(SK_PLATFORM STREQUAL "xcode")
	enable_language(OBJCXX)
endif()

include("${CMAKE_SOURCE_DIR}/cmake/SkPlatform.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/SkSkia.cmake")

add_subdirectory(Libraries/SkRoot)
add_subdirectory(Libraries/SkFormat)
add_subdirectory(Libraries/SkWord)
add_subdirectory(Libraries/SkUI)
add_subdirectory(SkExample)
add_subdirectory(SkDesigner)
