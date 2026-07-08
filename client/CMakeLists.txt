add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/vendor)

add_executable(client WIN32)

default_options(client)

target_link_libraries(client PRIVATE common)
target_link_libraries(client PRIVATE OgreMain SDL3::SDL3-static)

target_include_directories(client PRIVATE ${CMAKE_CURRENT_LIST_DIR}/include)

target_sources(
		client PRIVATE
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/client/client.hpp

		${CMAKE_CURRENT_LIST_DIR}/client.cpp
		${CMAKE_CURRENT_LIST_DIR}/main.cpp)
