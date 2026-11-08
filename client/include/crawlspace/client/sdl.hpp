#pragma once

#include <crawlspace/common/error.hpp>

// ReSharper disable once CppUnusedIncludeDirective
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_pixels.h>

namespace crawlspace::client {
	[[noreturn]]
	void fatal_error(
			const std::shared_ptr<spdlog::logger>&,
			const std::string&);

	void create_sdl_environment(const std::shared_ptr<spdlog::logger>&);
	void destroy_sdl_environment();

	std::string_view pixel_format_name(SDL_PixelFormat);
}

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
