file(GLOB_RECURSE SK_UI_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp")
file(GLOB_RECURSE SK_UI_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp")

add_library(SkUI ${SK_UI_HEADERS} ${SK_UI_SOURCES})

# The macOS file dialog and the menu bar glue. Other platforms never compile them.
if(SK_PLATFORM STREQUAL "xcode")
	file(GLOB_RECURSE SK_UI_OBJCXX CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/*.mm")
	target_sources(SkUI PRIVATE ${SK_UI_OBJCXX})
endif()

target_include_directories(SkUI PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}/include"
	"${SK_ROOT}/Libraries/SkRoot/include"
	"${SK_ROOT}/Libraries/SkFormat/include"
	"${SK_ROOT}/Libraries/SkWord/include"
	"${SK_THIRD_PARTY}/rapidjson/include"
	"${SK_THIRD_PARTY}/rapidxml"
	"${SK_SKIA_DIR}")

# The desktop portal (file dialog). Without gio the dialog uses zenity or kdialog.
# An application that links SkUI then links gio as well.
if(SK_PLATFORM STREQUAL "unix")
	find_package(PkgConfig QUIET)
	if(PkgConfig_FOUND)
		pkg_check_modules(SK_GIO QUIET gio-2.0)
	endif()
	if(SK_GIO_FOUND)
		message(STATUS "SkFileDialog: portal on (gio-2.0)")
		target_compile_definitions(SkUI PRIVATE SK_HAVE_GIO)
		target_include_directories(SkUI PRIVATE ${SK_GIO_INCLUDE_DIRS})
		target_link_libraries(SkUI PUBLIC ${SK_GIO_LIBRARIES})
	else()
		message(STATUS "SkFileDialog: gio-2.0 not found, zenity and kdialog only")
	endif()
endif()
