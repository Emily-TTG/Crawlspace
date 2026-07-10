add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/vendor)

add_library(common STATIC)

target_compile_features(common PUBLIC cxx_std_23)
default_options(common)

target_precompile_headers(
		common PUBLIC
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/pch.hpp)

target_link_libraries(
		common PUBLIC
		Boost::asio Boost::container Boost::function_types Boost::lockfree Boost::mp11 Boost::outcome Boost::pfr Boost::type_index Boost::unordered Boost::uuid
		EnTT::EnTT
		frozen::frozen
		function2::function2
		glm::glm
		sodium
		magic_enum::magic_enum
		TBB::tbb
		spdlog::spdlog)

set(CRAWLSPACE_COMMON_UNIX ${CMAKE_CURRENT_LIST_DIR}/platform/unix)
set(CRAWLSPACE_COMMON_NATIVE ${CMAKE_CURRENT_LIST_DIR}/platform/native)
set(CRAWLSPACE_COMMON_WINDOWS ${CMAKE_CURRENT_LIST_DIR}/platform/windows)

target_include_directories(
		common PUBLIC
		${CMAKE_CURRENT_LIST_DIR}/include
		$<$<NOT:$<PLATFORM_ID:Emscripten>>:${CRAWLSPACE_COMMON_NATIVE}/include>)

target_compile_definitions(
		common PUBLIC
		$<$<CONFIG:Debug>:SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_TRACE>)

target_sources(
		common PUBLIC
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/async.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/async.inl
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/component.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/error.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/hash.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/log.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/net.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/pch.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/protocol.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/scene.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/secure.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/session.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/common/session.inl

		$<$<NOT:$<PLATFORM_ID:Emscripten>>:${CRAWLSPACE_COMMON_NATIVE}/include/crawlspace/net/transport.hpp>)

target_sources(
		common PRIVATE
		${CMAKE_CURRENT_LIST_DIR}/error.cpp
		${CMAKE_CURRENT_LIST_DIR}/log.cpp
		${CMAKE_CURRENT_LIST_DIR}/protocol.cpp

		$<$<NOT:$<PLATFORM_ID:Windows>>:${CRAWLSPACE_COMMON_UNIX}/error.cpp>

		$<$<NOT:$<PLATFORM_ID:Emscripten>>:${CRAWLSPACE_COMMON_NATIVE}/transport.cpp>

		$<$<PLATFORM_ID:Windows>:${CRAWLSPACE_COMMON_WINDOWS}/error.cpp>)
