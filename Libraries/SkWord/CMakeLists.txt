file(GLOB_RECURSE SK_WORD_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp")
file(GLOB_RECURSE SK_WORD_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp")

add_library(SkWord ${SK_WORD_HEADERS} ${SK_WORD_SOURCES})

target_include_directories(SkWord PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}/include"
	"${SK_ROOT}/Libraries/SkRoot/include"
	"${SK_ROOT}/Libraries/SkFormat/include"
	"${SK_ROOT}/Libraries/SkUI/include"
	"${SK_THIRD_PARTY}/rapidjson/include"
	"${SK_THIRD_PARTY}/rapidxml"
	"${SK_SKIA_DIR}")
