add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/vendor)

add_executable(client WIN32)

crawlspace_default_options(client)

target_link_libraries(client PRIVATE common server)
# TODO(Emily): Objective-C language enable breaks modern CMake on macOS?
target_link_libraries(
		client PRIVATE
		OgreMain
		OgreRTShaderSystem
		RenderSystem_GL
		rmlui
		SDL3::SDL3-static)

set(CRAWLSPACE_CLIENT_NATIVE ${CMAKE_CURRENT_LIST_DIR}/platform/native)
set(CRAWLSPACE_CLIENT_WEB ${CMAKE_CURRENT_LIST_DIR}/platform/web)

target_include_directories(
		client PRIVATE
		${CMAKE_CURRENT_LIST_DIR}/include

		$<$<PLATFORM_ID:Emscripten>:${CRAWLSPACE_CLIENT_WEB}/include/crawlspace/net/transport.hpp>)

target_sources(
		client PRIVATE
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/client/client.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/client/display.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/client/event.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/client/event.inl
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/client/formatter.inl
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/client/ogre.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/client/sdl.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/client/state.hpp

		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/client/rml/render.hpp
		${CMAKE_CURRENT_LIST_DIR}/include/crawlspace/client/rml/system.hpp

		${CMAKE_CURRENT_LIST_DIR}/client.cpp
		${CMAKE_CURRENT_LIST_DIR}/display.cpp
		${CMAKE_CURRENT_LIST_DIR}/event.cpp
		${CMAKE_CURRENT_LIST_DIR}/handler.cpp
		${CMAKE_CURRENT_LIST_DIR}/main.cpp
		${CMAKE_CURRENT_LIST_DIR}/ogre.cpp
		${CMAKE_CURRENT_LIST_DIR}/sdl.cpp

		${CMAKE_CURRENT_LIST_DIR}/rml/render.cpp
		${CMAKE_CURRENT_LIST_DIR}/rml/system.cpp

		$<$<NOT:$<PLATFORM_ID:Emscripten>>:${CRAWLSPACE_CLIENT_NATIVE}/connect.cpp>

		$<$<PLATFORM_ID:Emscripten>:${CRAWLSPACE_CLIENT_WEB}/connect.cpp>
		$<$<PLATFORM_ID:Emscripten>:${CRAWLSPACE_CLIENT_WEB}/transport.cpp>)
