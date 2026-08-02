cmake_minimum_required(VERSION 4.4)

if(EMSCRIPTEN)
	set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
endif()

project(Crawlspace C CXX)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
cmake_policy(SET CMP0077 NEW)

include(${CMAKE_CURRENT_LIST_DIR}/cmake/Diagnostics.cmake)

include(CheckCSourceCompiles)

option(CRAWLSPACE_STRICT_DIAGNOSTICS "Enable strict diagnostics" OFF)
option(CRAWLSPACE_TIME_TRACE "Enable Clang time tracing" OFF)
option(CRAWLSPACE_APPLE_X86 "Enable x86-specific options on Apple targets" OFF)
set(CRAWLSPACE_USERNAME_MAX "32" CACHE STRING "The maximum username length")

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

function(crawlspace_default_options TARGET)
	if(${CRAWLSPACE_STRICT_DIAGNOSTICS})
		c_strict_diagnostics(${TARGET})
	endif()

	target_compile_options(
			${TARGET} PRIVATE
			"$<$<CXX_COMPILER_FRONTEND_VARIANT:GNU>:-fmacro-prefix-map=${CMAKE_SOURCE_DIR}=.>")

	if(${CRAWLSPACE_TIME_TRACE})
		target_compile_options(
				${TARGET} PRIVATE
				"$<$<CXX_COMPILER_ID:Clang>:-ftime-trace>")
	endif()

	set_target_properties(${TARGET} PROPERTIES FOLDER Crawlspace)
endfunction()

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/common)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/client)

if(NOT EMSCRIPTEN)
	add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/server)
endif()
