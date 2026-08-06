cmake_minimum_required(VERSION 4.4)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(EMSCRIPTEN)
	set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
endif()

project(Crawlspace C CXX)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
cmake_policy(SET CMP0077 NEW)

include(${CMAKE_CURRENT_LIST_DIR}/cmake/Diagnostics.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/Math.cmake)

enable_fast_math()

set(CRAWLSPACE_RELEASE_CONFIGS "Release,RelWithDebInfo,MinSizeRel")
set(CRAWLSPACE_DEBUG_CONFIGS "Debug")

include(CheckCSourceCompiles)
include(CheckIPOSupported)

check_ipo_supported()

option(CRAWLSPACE_STRICT_DIAGNOSTICS "Enable strict diagnostics" OFF)
option(CRAWLSPACE_TIME_TRACE "Enable Clang time tracing" OFF)
option(CRAWLSPACE_APPLE_X86 "Enable x86-specific options on Apple targets" OFF)
option(CRAWLSPACE_PROFILING "Enable runtime profiling with Tracy" OFF)
option(CRAWLSPACE_PROFILING_PUBLIC "Enable profiling from non-local Tracy" OFF)
option(CRAWLSPACE_PROFILE_ALLOCATIONS "Report allocations to Tracy" OFF)
set(CRAWLSPACE_PROFILE_ALLOCATION_CALLSTACK_DEPTH "0" CACHE STRING "Callstack depth for profiled allocations")
set(CRAWLSPACE_USERNAME_MAX "32" CACHE STRING "The maximum username length")

if(EMSCRIPTEN AND CRAWLSPACE_PROFILING)
	message(FATAL_ERROR "Profiling is unsupported under Emscripten")
endif()

# TODO(Emily): Following flags needed globally under Emscripten builds:
#              - `-fwasm-exceptions`
#              - `-sENVIRONMENT=web`
#              - `-sFILESYSTEM=0`
#              - `--closure 1`
#              - `-sMALLOC=emmalloc`
#              - `-sEXPORTED_RUNTIME_METHODS=[]`
#              - `-sSTRICT=1`

set(
		CMAKE_MSVC_RUNTIME_LIBRARY
		"MultiThreaded$<$<CONFIG:${CRAWLSPACE_DEBUG_CONFIGS}>:Debug>")

function(crawlspace_default_options TARGET)
	get_target_property(_TARGET_TYPE ${TARGET} TYPE)

	if(${_TARGET_TYPE} STREQUAL "EXECUTABLE")
		install(TARGETS ${TARGET})
	endif()

	target_compile_options(${TARGET} PRIVATE
			"$<$<CONFIG:${CRAWLSPACE_RELEASE_CONFIGS}>:-fomit-frame-pointer>")

	if(${CRAWLSPACE_STRICT_DIAGNOSTICS})
		c_strict_diagnostics(${TARGET})
	endif()

	set_target_properties(
			${TARGET} PROPERTIES
			INTERPROCEDURAL_OPTIMIZATION TRUE)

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
