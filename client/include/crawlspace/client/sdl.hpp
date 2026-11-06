#pragma once

#include <crawlspace/common/error.hpp>

#include <SDL3/SDL_error.h>

namespace crawlspace::client {}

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
