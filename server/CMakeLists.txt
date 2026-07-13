add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/vendor)

add_executable(server)

default_options(server)

target_link_libraries(server PRIVATE common)
target_link_libraries(server PRIVATE SQLiteCpp isocline)

target_include_directories(server PRIVATE ${CMAKE_CURRENT_LIST_DIR}/include)

# TODO(Emily): Isocline failed to merge #32 so we need to poke some internals.
target_include_directories(
		server SYSTEM PRIVATE
		${CMAKE_CURRENT_LIST_DIR}/vendor)

set_property(
		DIRECTORY APPEND
		PROPERTY CMAKE_CONFIGURE_DEPENDS
		${CMAKE_CURRENT_LIST_DIR}/schema.sql.in)

set(CRAWLSPACE_SCHEMA_FILE ${CMAKE_CURRENT_BINARY_DIR}/schema.sql)
configure_file(
		${CMAKE_CURRENT_LIST_DIR}/schema.sql.in
		${CRAWLSPACE_SCHEMA_FILE} @ONLY)

target_compile_definitions(
		server PRIVATE
		CRAWLSPACE_SQL_SCHEMA=\"server/schema.sql\")

file(READ ${CRAWLSPACE_SCHEMA_FILE} CRAWLSPACE_SCHEMA_SQL)
set_property(
		DIRECTORY APPEND
		PROPERTY CMAKE_CONFIGURE_DEPENDS
		${CMAKE_CURRENT_LIST_DIR}/schema.sql)

configure_file(
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/schema.hpp.in
		${CMAKE_CURRENT_BINARY_DIR}/include/crawlspace/server/schema.hpp @ONLY)

set(CRAWLSPACE_SERVER_UNIX ${CMAKE_CURRENT_LIST_DIR}/platform/unix)
set(CRAWLSPACE_SERVER_WINDOWS ${CMAKE_CURRENT_LIST_DIR}/platform/windows)

target_include_directories(server PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/include)

target_sources(
		server PRIVATE
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/database.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/datagram.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/console.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/state.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/server.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/sinks.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/sinks.inl
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/server/world.hpp

		${CMAKE_CURRENT_LIST_DIR}/database.cpp
		${CMAKE_CURRENT_LIST_DIR}/datagram.cpp
		${CMAKE_CURRENT_LIST_DIR}/console.cpp
		${CMAKE_CURRENT_LIST_DIR}/main.cpp
		${CMAKE_CURRENT_LIST_DIR}/server.cpp
		${CMAKE_CURRENT_LIST_DIR}/world.cpp

		$<$<NOT:$<PLATFORM_ID:Windows>>:${CRAWLSPACE_SERVER_UNIX}/console.cpp>

		$<$<PLATFORM_ID:Windows>:${CRAWLSPACE_SERVER_WINDOWS}/console.cpp>

		${CMAKE_CURRENT_BINARY_DIR}/include/crawlspace/server/schema.hpp)
