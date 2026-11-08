#include <crawlspace/client/event.hpp>

namespace crawlspace::client {
	template<>
	awaitable dispatch::event<SDL_EVENT_WINDOW_CLOSE_REQUESTED>(
			const SDL_WindowEvent&) {

		close_requested = true;
		co_return;
	}

	template<>
	awaitable dispatch::event<SDL_EVENT_QUIT>(
			const SDL_QuitEvent&) {

		close_requested = true;
		co_return;
	}
}
