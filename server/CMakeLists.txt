add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/vendor)

set_property(
		DIRECTORY APPEND
		PROPERTY CMAKE_CONFIGURE_DEPENDS
		${CMAKE_CURRENT_LIST_DIR}/schema.sql.in)

configure_file(
		${CMAKE_CURRENT_LIST_DIR}/schema.sql.in
		${CMAKE_CURRENT_BINARY_DIR}/schema.sql @ONLY)

file(READ ${CMAKE_CURRENT_BINARY_DIR}/schema.sql CRAWLSPACE_SCHEMA_SQL)

configure_file(
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/schema.hpp.in
		${CMAKE_CURRENT_BINARY_DIR}/include/crawlspace/server/schema.hpp @ONLY)

add_library(server STATIC)

crawlspace_default_options(server)

target_link_libraries(server PUBLIC common)
target_link_libraries(server PUBLIC SQLiteCpp isocline)

target_include_directories(
		server PUBLIC
		${CMAKE_CURRENT_LIST_DIR}/include
		${CMAKE_CURRENT_BINARY_DIR}/include
		# NOTE: Isocline failed to merge #32 so we need to poke some internals.
		${CMAKE_CURRENT_LIST_DIR}/vendor)

target_compile_definitions(
		server PUBLIC
		CRAWLSPACE_SQL_SCHEMA=\"server/schema.sql\")

set(CRAWLSPACE_SERVER_UNIX ${CMAKE_CURRENT_LIST_DIR}/platform/unix)
set(CRAWLSPACE_SERVER_WINDOWS ${CMAKE_CURRENT_LIST_DIR}/platform/windows)

target_sources(
		server PUBLIC
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/config.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/console.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/database.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/datagram.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/providers.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/state.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/server.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/sinks.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/sinks.inl
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/world.hpp

		${CMAKE_CURRENT_BINARY_DIR}/include/crawlspace/server/schema.hpp)

target_sources(
		server PRIVATE
		${CMAKE_CURRENT_LIST_DIR}/console.cpp
		${CMAKE_CURRENT_LIST_DIR}/database.cpp
		${CMAKE_CURRENT_LIST_DIR}/datagram.cpp
		${CMAKE_CURRENT_LIST_DIR}/providers.cpp
		${CMAKE_CURRENT_LIST_DIR}/server.cpp
		${CMAKE_CURRENT_LIST_DIR}/world.cpp

		$<$<NOT:$<PLATFORM_ID:Windows>>:${CRAWLSPACE_SERVER_UNIX}/console.cpp>

		$<$<PLATFORM_ID:Windows>:${CRAWLSPACE_SERVER_WINDOWS}/console.cpp>)

if(NOT EMSCRIPTEN)
	add_executable(server-runtime)
	target_sources(server-runtime PRIVATE ${CMAKE_CURRENT_LIST_DIR}/main.cpp)

	crawlspace_default_options(server-runtime)

	target_link_libraries(server-runtime PRIVATE server)
endif()
