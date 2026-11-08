#pragma once

// ReSharper disable once CppUnusedIncludeDirective
#include <crawlspace/client/sdl.hpp>
#include <crawlspace/client/event.hpp>

namespace crawlspace::client {
	template<SDL_EventType kind, typename type>
	awaitable dispatch::event(const type&) {
		co_await event<kind>();
		co_return;
	}

	template<SDL_EventType kind>
	// ReSharper disable once CppMemberFunctionMayBeConst
	awaitable dispatch::event() {
		static bool warned = false;

		if(!warned) {
			warned = true;

			SPDLOG_LOGGER_TRACE(
					logger,
					"unhandled event type '{}'",
					magic_enum::enum_name(kind));
		}

		co_return;
	}
}
