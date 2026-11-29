file(GLOB_RECURSE SK_DESIGNER_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp")
file(GLOB_RECURSE SK_DESIGNER_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp")

add_executable(SkDesigner ${SK_DESIGNER_HEADERS} ${SK_DESIGNER_SOURCES})

if(SK_PLATFORM STREQUAL "xcode")
	set_target_properties(SkDesigner PROPERTIES
		MACOSX_BUNDLE ON
		MACOSX_BUNDLE_GUI_IDENTIFIER "com.sker.SkDesigner"
		MACOSX_BUNDLE_BUNDLE_NAME "SkDesigner"
		XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "com.sker.SkDesigner")
elseif(SK_PLATFORM STREQUAL "windows")
	set_target_properties(SkDesigner PROPERTIES WIN32_EXECUTABLE ON)
endif()

# css/, xml/ and this application's svg/ sit next to this file. Shared icons are <repo>/svg.
# In the browser the page copies both trees to /SkDesigner and /svg.
if(SK_PLATFORM STREQUAL "wasm")
	target_compile_definitions(SkDesigner PRIVATE
		"SK_DESIGNER_DIR=\"/SkDesigner\""
		"SK_SHARED_SVG_DIR=\"/svg\"")
else()
	target_compile_definitions(SkDesigner PRIVATE
		"SK_DESIGNER_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}\""
		"SK_SHARED_SVG_DIR=\"${SK_ROOT}/svg\"")
endif()

sk_link_app(SkDesigner createSkDesigner)
