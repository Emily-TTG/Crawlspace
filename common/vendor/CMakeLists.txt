set(BUILD_SHARED_LIBS OFF)

set(BOOST_INCLUDE_LIBRARIES asio container function_types lockfree mp11 outcome pfr type_index unordered uuid)
set(BOOST_RUNTIME_LINK static)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/boost SYSTEM)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/entt SYSTEM)

set(INSTALL_SUBPROJECTS OFF)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/frozen SYSTEM)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/function2 SYSTEM)

set(GLM_ENABLE_CXX_20 ON)
set(GLM_ENABLE_LANG_EXTENSIONS ON)
set(GLM_ENABLE_FAST_MATH ON)
if(NOT EMSCRIPTEN)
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

set(SPDLOG_ENABLE_PCH ON)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/spdlog SYSTEM)
