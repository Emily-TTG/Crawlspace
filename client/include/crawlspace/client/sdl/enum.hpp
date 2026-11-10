#pragma once

#include <SDL3/SDL_events.h>

// NOTE(Emily): Quite expensive, use electively.

template<>
struct magic_enum::customize::enum_range<SDL_EventType> {
	static constexpr int min = SDL_EVENT_FIRST;
	static constexpr int max = SDL_EVENT_LAST;
};
