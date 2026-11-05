cmake_minimum_required(VERSION 4.4)

# TODO(Emily): Tracy still grabs CPM stuff on fresh config.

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

check_ipo_supported(
		RESULT CRAWLSPACE_IPO_SUPPORTED
		LANGUAGES CXX)

option(CRAWLSPACE_STRICT_DIAGNOSTICS "Enable strict diagnostics" OFF)
option(CRAWLSPACE_TIME_TRACE "Enable Clang time tracing" OFF)
option(CRAWLSPACE_APPLE_X86 "Enable x86-specific options on Apple targets" OFF)
option(CRAWLSPACE_PROFILING "Enable runtime profiling with Tracy" OFF)
option(CRAWLSPACE_PROFILING_PUBLIC "Enable profiling from non-local Tracy" OFF)
option(CRAWLSPACE_PROFILE_ALLOCATIONS "Report allocations to Tracy" OFF)
option(CRAWLSPACE_UBSAN "Enable undefined behaviour sanitizer" OFF)
option(CRAWLSPACE_ASAN "Enable address sanitizer" OFF)
option(CRAWLSPACE_TSAN "Enable thread sanitizer" OFF)
option(CRAWLSPACE_HARDEN_ALLOCATOR "Use mimalloc security mitigations" ON)
option(CRAWLSPACE_VALGRIND "Enable Valgrind interop in mimalloc" OFF)
set(CRAWLSPACE_PROFILE_ALLOCATION_CALLSTACK_DEPTH "0" CACHE STRING "Callstack depth for profiled allocations")
set(CRAWLSPACE_USERNAME_MAX "32" CACHE STRING "The maximum username length")

if(CRAWLSPACE_ASAN AND CRAWLSPACE_TSAN)
	message(FATAL_ERROR "Address and thread sanitizer are mutually exclusive")
endif()

if(CRAWLSPACE_ASAN)
	set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fsanitize=address")
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address")
	set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=address")
endif()

if(CRAWLSPACE_TSAN)
	set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fsanitize=thread")
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=thread")
	set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=thread")
endif()

if(CRAWLSPACE_UBSAN)
	set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fsanitize=undefined")
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=undefined")
	set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=undefined")
endif()

if(CRAWLSPACE_ASAN OR CRAWLSPACE_TSAN OR CRAWLSPACE_UBSAN)
	set(CRAWLSPACE_SANITIZING ON)

	set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fno-omit-frame-pointer -g")
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fno-omit-frame-pointer -g")
endif()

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

	if(NOT CRAWLSPACE_SANITIZING)
		target_compile_options(${TARGET} PRIVATE
				"$<$<CONFIG:${CRAWLSPACE_RELEASE_CONFIGS}>:-fomit-frame-pointer>")
	endif()

	if(${CRAWLSPACE_STRICT_DIAGNOSTICS})
		c_strict_diagnostics(${TARGET})
	endif()

	if(${CRAWLSPACE_IPO_SUPPORTED})
		set_target_properties(
				${TARGET} PROPERTIES
				INTERPROCEDURAL_OPTIMIZATION TRUE)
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
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/server)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/client)

