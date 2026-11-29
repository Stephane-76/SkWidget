file(GLOB_RECURSE SK_FORMAT_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp")
file(GLOB_RECURSE SK_FORMAT_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp")

add_library(SkFormat ${SK_FORMAT_HEADERS} ${SK_FORMAT_SOURCES})

target_include_directories(SkFormat PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}/include"
	"${SK_ROOT}/Libraries/SkRoot/include"
	"${SK_THIRD_PARTY}/rapidjson/include"
	"${SK_THIRD_PARTY}/rapidxml")
