file(GLOB_RECURSE SK_EXAMPLE_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp")
file(GLOB_RECURSE SK_EXAMPLE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp")

add_executable(SkExample ${SK_EXAMPLE_HEADERS} ${SK_EXAMPLE_SOURCES})

if(SK_PLATFORM STREQUAL "xcode")
	target_sources(SkExample PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/source/SkMenuBarMac.mm")
	set_target_properties(SkExample PROPERTIES
		MACOSX_BUNDLE ON
		MACOSX_BUNDLE_GUI_IDENTIFIER "com.sker.SkExample"
		MACOSX_BUNDLE_BUNDLE_NAME "SkExample"
		XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "com.sker.SkExample")
elseif(SK_PLATFORM STREQUAL "windows")
	set_target_properties(SkExample PROPERTIES WIN32_EXECUTABLE ON)
endif()

# xml/ and this application's svg/ sit next to this file. Shared icons are <repo>/svg.
# In the browser the page copies both trees to /SkExample and /svg.
if(SK_PLATFORM STREQUAL "wasm")
	target_compile_definitions(SkExample PRIVATE
		"SK_EXAMPLE_DIR=\"/SkExample\""
		"SK_SHARED_SVG_DIR=\"/svg\"")
else()
	target_compile_definitions(SkExample PRIVATE
		"SK_EXAMPLE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}\""
		"SK_SHARED_SVG_DIR=\"${SK_ROOT}/svg\"")
endif()

sk_link_app(SkExample createSkExample)
