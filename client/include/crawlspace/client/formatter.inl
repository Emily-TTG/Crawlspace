#pragma once

#include <crawlspace/client/sdl.hpp>

#include <SDL3/SDL_video.h>

template<>
struct std::formatter<SDL_DisplayMode> {
	template<class context>
	// ReSharper disable once CppMemberFunctionMayBeStatic
	constexpr context::iterator parse(context& ctx) {
		return ctx.begin();
	}

	template<class context>
	// ReSharper disable once CppMemberFunctionMayBeStatic
	context::iterator format(
			const SDL_DisplayMode& mode,
			context& ctx) const {

		std::ostringstream out{};
		out << mode.w << 'x' << mode.h;
		out << '@' << mode.refresh_rate << ' ';
		out << crawlspace::client::pixel_format_name(mode.format);

		return std::ranges::copy(std::move(out).str(), ctx.out()).out;
	}
};
