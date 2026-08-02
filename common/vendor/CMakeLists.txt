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
		type_index
		unordered
		url
		uuid
		variant)

set(BOOST_RUNTIME_LINK static)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/boost SYSTEM)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/abnf2spirit)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/entt SYSTEM)

set(INSTALL_SUBPROJECTS OFF)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/frozen SYSTEM)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/function2 SYSTEM)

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
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/glm SYSTEM)

set(SODIUM_STATIC ON)
set(SODIUM_DISABLE_TESTS ON)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/libsodium SYSTEM)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/magic_enum SYSTEM)

set(TBB_TEST OFF)
set(TBB_STRICT OFF)
set(TBB_INSTALL OFF)
set(TBB_CONTROL_FLOW_GUARD ON)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/onetbb SYSTEM)

set(SIMDJSON_DISABLE_DEPRECATED_API ON)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/simdjson SYSTEM)

set(SPDLOG_ENABLE_PCH ON)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/spdlog SYSTEM)

# TODO(Emily): Watch `spirit_x4` for Boost top level project merge.
set(BOOST_SUPERPROJECT_VERSION 1.91.0)
set(BUILD_TESTING OFF)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/spirit_x4 SYSTEM)
