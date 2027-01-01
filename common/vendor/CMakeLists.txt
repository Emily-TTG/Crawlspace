set(BUILD_SHARED_LIBS OFF)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/abnf2spirit EXCLUDE_FROM_ALL)

set(
		BOOST_INCLUDE_LIBRARIES
		algorithm
		asio
		beast
		bimap
		container
		function_types
		fusion
		iostreams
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

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/blake3/c SYSTEM EXCLUDE_FROM_ALL)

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

file(MAKE_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/.quickcpplib_use_siblings)

if(NOT EMSCRIPTEN)
	set(llfio_IS_DEPENDENCY ON)
	set(LLFIO_BUILD_EXAMPLES OFF)
	set(LLFIO_USE_EXPERIMENTAL_SG14_STATUS_CODE ON)
	add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/llfio SYSTEM EXCLUDE_FROM_ALL)
endif()

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/magic_enum SYSTEM EXCLUDE_FROM_ALL)

# TODO(Emily): Plug this into memory pooling.
set(MI_OVERRIDE ON)
set(MI_SECURE ${CRAWLSPACE_HARDEN_ALLOCATOR})
if(NOT EMSCRIPTEN)
	set(MI_OPT_ARCH ON)
	set(MI_OPT_SIMD ON)
endif()
set(MI_BUILD_SHARED OFF)
set(MI_BUILD_OBJECT OFF)
set(MI_BUILD_TESTS OFF)
set(MI_TRACK_VALGRIND ${CRAWLSPACE_VALGRIND})
set(MI_TRACK_ASAN ${CRAWLSPACE_ASAN})
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/mimalloc SYSTEM EXCLUDE_FROM_ALL)

set(TBB_TEST OFF)
set(TBB_STRICT OFF)
set(TBB_INSTALL OFF)
set(TBB_CONTROL_FLOW_GUARD ON)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/onetbb SYSTEM EXCLUDE_FROM_ALL)

set(SIMDJSON_DISABLE_DEPRECATED_API ON)
set(SIMDJSON_STATIC_REFLECTION ON)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/simdjson SYSTEM EXCLUDE_FROM_ALL)

set(SPDLOG_ENABLE_PCH ON)
set(SPDLOG_USE_STD_FORMAT ON)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/spdlog SYSTEM EXCLUDE_FROM_ALL)

# TODO(Emily): Watch `spirit_x4` for Boost top level project merge.
set(BOOST_SUPERPROJECT_VERSION 1.91.0)
set(BUILD_TESTING OFF)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/spirit_x4 SYSTEM EXCLUDE_FROM_ALL)

# TODO(Emily): Could it be worth us rolling our own simdjson-based parser?
add_library(tinygltf STATIC)
set_target_properties(tinygltf PROPERTIES C_STANDARD 11)
target_include_directories(tinygltf PUBLIC ${CMAKE_CURRENT_LIST_DIR}/tinygltf)

target_sources(
		tinygltf PUBLIC
		${CMAKE_CURRENT_LIST_DIR}/tinygltf/tiny_gltf_v3.h
		${CMAKE_CURRENT_LIST_DIR}/tinygltf/tinygltf_json_c.h)

target_sources(
		tinygltf PRIVATE
		${CMAKE_CURRENT_LIST_DIR}/tinygltf/tiny_gltf_v3.c)
