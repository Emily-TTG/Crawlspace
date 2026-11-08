#pragma once

#include <crawlspace/common/error.hpp>

// ReSharper disable once CppUnusedIncludeDirective
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_events.h>

namespace crawlspace::client {
	// Display the error to the user.
	void telegraph_error(
			const std::shared_ptr<spdlog::logger>&,
			const std::string&,
			const std::source_location& = std::source_location::current());

	[[nodiscard]]
	bool create_sdl_environment(const std::shared_ptr<spdlog::logger>&);

	[[nodiscard]]
	std::string_view pixel_format_name(SDL_PixelFormat);
}

template<>
struct magic_enum::customize::enum_range<SDL_EventType> {
	static constexpr int min = SDL_EVENT_FIRST;
	static constexpr int max = SDL_EVENT_LAST;
};

#define CRAWLSPACE_ERROR_LOG_SDL_BASE(logger, call, context, condition) \
		CRAWLSPACE_ERROR_LOG_BASE( \
				logger, \
				call, \
				context, \
				condition, \
				SDL_GetError())

#define CRAWLSPACE_ERROR_LOG_SDL(logger, call, condition) \
		CRAWLSPACE_ERROR_LOG_SDL_BASE( \
				logger, \
				call, \
				#call, \
				condition)

#define CRAWLSPACE_ERROR_LOG_SDL_NULL(logger, call) \
		CRAWLSPACE_ERROR_LOG_SDL_BASE( \
				logger, \
				call, \
				#call, \
				== nullptr)

#define CRAWLSPACE_ERROR_LOG_SDL_BOOL(logger, call) \
		CRAWLSPACE_ERROR_LOG_SDL_BASE( \
				logger, \
				call, \
				#call, \
				== false)
