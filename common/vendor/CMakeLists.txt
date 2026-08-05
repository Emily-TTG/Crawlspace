set(BUILD_SHARED_LIBS OFF)

set(
		BOOST_INCLUDE_LIBRARIES
		asio
		beast
		container
		function_types
		fusion
		json
		lockfree
		mp11
		outcome
		pfr
		poly_collection
		preprocessor
		type_index
		unordered
		url
		uuid
		variant)

set(BOOST_RUNTIME_LINK static)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/boost SYSTEM EXCLUDE_FROM_ALL)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/abnf2spirit EXCLUDE_FROM_ALL)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/entt SYSTEM EXCLUDE_FROM_ALL)

set(INSTALL_SUBPROJECTS OFF)
set(frozen.installation OFF)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/frozen SYSTEM EXCLUDE_FROM_ALL)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/function2 SYSTEM EXCLUDE_FROM_ALL)

set(GLM_ENABLE_CXX_20 ON)
set(GLM_ENABLE_LANG_EXTENSIONS ON)
set(GLM_ENABLE_FAST_MATH ON)
if(NOT EMSCRIPTEN AND (NOT APPLE OR CRAWLSPACE_APPLE_X86))
	set(GLM_ENABLE_SIMD_SSE2 ON)
	set(GLM_ENABLE_SIMD_SSE3 ON)
	set(GLM_ENABLE_SIMD_SSSE3 ON)
	set(GLM_ENABLE_SIMD_SSE4_1 ON)
	set(GLM_ENABLE_SIMD_SSE4_2 ON)
	set(GLM_ENABLE_SIMD_AVX ON)
	set(GLM_ENABLE_SIMD_AVX2 ON)
endif()
set(GLM_ENABLE_SIMD_NEON ON) # Emscripten can use NEON.
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/glm SYSTEM EXCLUDE_FROM_ALL)

set(SODIUM_STATIC ON)
set(SODIUM_DISABLE_TESTS ON)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/libsodium SYSTEM EXCLUDE_FROM_ALL)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/magic_enum SYSTEM EXCLUDE_FROM_ALL)

set(TBB_TEST OFF)
set(TBB_STRICT OFF)
set(TBB_INSTALL OFF)
set(TBB_CONTROL_FLOW_GUARD ON)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/onetbb SYSTEM EXCLUDE_FROM_ALL)

set(SIMDJSON_DISABLE_DEPRECATED_API ON)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/simdjson SYSTEM EXCLUDE_FROM_ALL)

set(SPDLOG_ENABLE_PCH ON)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/spdlog SYSTEM EXCLUDE_FROM_ALL)

# TODO(Emily): Watch `spirit_x4` for Boost top level project merge.
set(BOOST_SUPERPROJECT_VERSION 1.91.0)
set(BUILD_TESTING OFF)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/spirit_x4 SYSTEM EXCLUDE_FROM_ALL)
