add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/vendor)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/tool/ianagen)

if(NOT EMSCRIPTEN)
	set_property(
			DIRECTORY APPEND
			PROPERTY CMAKE_CONFIGURE_DEPENDS
			${CMAKE_CURRENT_LIST_DIR}/platform/native/include/crawlspace/net/iana.inl.in)

	file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/include/crawlspace/net)
	configure_iana(
			"ae286e88894f2afe16c5b247387fad75"
			"7683440c979217938050de564753d3f7"
			${CMAKE_CURRENT_LIST_DIR}/platform/native/include/crawlspace/net/iana.inl.in
			${CMAKE_CURRENT_BINARY_DIR}/include/crawlspace/net/iana.inl)
endif()

find_package(Git REQUIRED)

execute_process(
		COMMAND ${GIT_EXECUTABLE} describe --always --dirty --abbrev=12
		WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
		COMMAND_ECHO STDOUT
		OUTPUT_VARIABLE CRAWLSPACE_VERSION_COMMIT
		OUTPUT_STRIP_TRAILING_WHITESPACE
		ERROR_QUIET
		RESULT_VARIABLE _GIT_RESULT)

if(NOT _GIT_RESULT EQUAL 0)
	message(
			FATAL_ERROR
			"git hash retrieval failed: ${_GIT_RESULT}")
endif()

set_property(
		DIRECTORY APPEND
		PROPERTY CMAKE_CONFIGURE_DEPENDS
		${CMAKE_SOURCE_DIR}/.git/HEAD)

configure_file(
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/version.hpp.in
		${CMAKE_CURRENT_BINARY_DIR}/include/crawlspace/common/version.hpp @ONLY)

add_library(common STATIC)

target_compile_features(common PUBLIC cxx_std_23)
crawlspace_default_options(common)

target_precompile_headers(
		common PUBLIC
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/pch.hpp)

target_link_libraries(
		common PUBLIC
		Boost::asio
		Boost::beast
		Boost::container
		Boost::function_types
		Boost::fusion
		Boost::json
		Boost::lockfree
		Boost::mp11
		Boost::outcome
		Boost::pfr
		Boost::poly_collection
		Boost::preprocessor
		Boost::spirit_x4
		Boost::type_index
		Boost::unordered
		Boost::url
		Boost::uuid

		abnf2spirit::mime
		BLAKE3::blake3
		EnTT::EnTT
		frozen::frozen
		function2::function2
		glm::glm
		sodium
		magic_enum::magic_enum
		$<LINK_LIBRARY:WHOLE_ARCHIVE,mimalloc-static>
		$<LINK_LIBRARY:WHOLE_ARCHIVE,TBB::tbb>
		simdjson::simdjson
		spdlog::spdlog)

if(CRAWLSPACE_PROFILING)
	target_link_libraries(common PUBLIC Tracy::TracyClient)
endif()

check_c_source_compiles(
		[[
		#include <sys/socket.h>
		int test = SO_REUSEPORT_LB;
		]]
		CRAWLSPACE_HAVE_SO_REUSEPORT_LB)

if(CRAWLSPACE_HAVE_SO_REUSEPORT_LB)
	target_compile_definitions(
			common PRIVATE
			CRAWLSPACE_REUSEPORT_OPTION=SO_REUSEPORT_LB)

	set(CRAWLSPACE_HAVE_REUSEPORT TRUE)
else()
	check_c_source_compiles(
			[[
			#include <sys/socket.h>
			#ifndef __linux__
			# error "SO_REUSEPORT behaves differently on non-Linux systems"
			#endif
			int test = SO_REUSEPORT;
			]]
			CRAWLSPACE_HAVE_SO_REUSEPORT)

	if(CRAWLSPACE_HAVE_SO_REUSEPORT)
		target_compile_definitions(
				common PRIVATE
				CRAWLSPACE_REUSEPORT_OPTION=SO_REUSEPORT)

		set(CRAWLSPACE_HAVE_REUSEPORT TRUE)
	endif()
endif()

if(CRAWLSPACE_PROFILING)
	target_compile_definitions(
			common PUBLIC
			CRAWLSPACE_PROFILING
			CRAWLSPACE_PROFILE_ALLOCATION_CALLSTACK_DEPTH=${CRAWLSPACE_PROFILE_ALLOCATION_CALLSTACK_DEPTH})

	if(CRAWLSPACE_PROFILE_ALLOCATIONS)
		target_compile_definitions(
				common PUBLIC
				CRAWLSPACE_PROFILE_ALLOCATIONS)
	endif()
endif()

set(CRAWLSPACE_COMMON_EXCLUSIVE_PORT ${CMAKE_CURRENT_LIST_DIR}/platform/exclusive_port)
set(CRAWLSPACE_COMMON_REUSE_PORT ${CMAKE_CURRENT_LIST_DIR}/platform/reuse_port)

set(CRAWLSPACE_COMMON_UNIX ${CMAKE_CURRENT_LIST_DIR}/platform/unix)
set(CRAWLSPACE_COMMON_NATIVE ${CMAKE_CURRENT_LIST_DIR}/platform/native)
set(CRAWLSPACE_COMMON_WINDOWS ${CMAKE_CURRENT_LIST_DIR}/platform/windows)

target_include_directories(
		common PUBLIC
		${CMAKE_CURRENT_LIST_DIR}/include
		$<$<NOT:$<PLATFORM_ID:Emscripten>>:${CRAWLSPACE_COMMON_NATIVE}/include>)

target_include_directories(
		common PRIVATE
		${CMAKE_CURRENT_BINARY_DIR}/include)

target_compile_definitions(
		common PUBLIC
		$<$<CONFIG:Debug>:SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_TRACE>
		CRAWLSPACE_USERNAME_MAX=${CRAWLSPACE_USERNAME_MAX})

target_sources(
		common PUBLIC
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/allocator.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/async.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/async.inl
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/component.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/config.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/error.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/formatter.inl
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/log.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/net.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/pch.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/profile.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/protocol.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/secure.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/session.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/session.inl
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/sinks.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/sinks.inl
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/state.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/syscall.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/url.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/version.hpp.in
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/world.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/world.inl

		$<$<NOT:$<PLATFORM_ID:Emscripten>>:${CRAWLSPACE_COMMON_NATIVE}/include/crawlspace/net/transport.hpp>
		$<$<NOT:$<PLATFORM_ID:Emscripten>>:${CRAWLSPACE_COMMON_NATIVE}/include/crawlspace/net/web.hpp>)

target_sources(
		common PRIVATE
		${CMAKE_CURRENT_LIST_DIR}/allocator.cpp
		${CMAKE_CURRENT_LIST_DIR}/async.cpp
		${CMAKE_CURRENT_LIST_DIR}/error.cpp
		${CMAKE_CURRENT_LIST_DIR}/log.cpp
		${CMAKE_CURRENT_LIST_DIR}/net.cpp
		${CMAKE_CURRENT_LIST_DIR}/profile.cpp
		${CMAKE_CURRENT_LIST_DIR}/protocol.cpp
		${CMAKE_CURRENT_LIST_DIR}/url.cpp
		${CMAKE_CURRENT_LIST_DIR}/world.cpp

		${CMAKE_CURRENT_BINARY_DIR}/include/crawlspace/common/version.hpp

		$<$<NOT:$<PLATFORM_ID:Windows>>:${CRAWLSPACE_COMMON_UNIX}/error.cpp>

		$<$<NOT:$<PLATFORM_ID:Emscripten>>:${CRAWLSPACE_COMMON_NATIVE}/transport.cpp>
		$<$<NOT:$<PLATFORM_ID:Emscripten>>:${CRAWLSPACE_COMMON_NATIVE}/web.cpp>
		$<$<NOT:$<PLATFORM_ID:Emscripten>>:${CMAKE_CURRENT_BINARY_DIR}/include/crawlspace/net/iana.inl>

		$<$<PLATFORM_ID:Windows>:${CRAWLSPACE_COMMON_WINDOWS}/error.cpp>)

if(CRAWLSPACE_HAVE_REUSEPORT)
	target_sources(
			common PRIVATE
			${CRAWLSPACE_COMMON_REUSE_PORT}/transport.cpp)
else()
	target_sources(
			common PRIVATE
			${CRAWLSPACE_COMMON_EXCLUSIVE_PORT}/transport.cpp)
endif()
