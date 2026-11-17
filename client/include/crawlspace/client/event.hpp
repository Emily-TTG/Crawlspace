#pragma once

#include <crawlspace/common/async.hpp>

#include <SDL3/SDL_events.h>

namespace crawlspace::client {
	class dispatch {
	private:
		std::shared_ptr<spdlog::logger> logger;

		bool close_requested;

	public:
		// ReSharper disable once CppNonExplicitConvertingConstructor
		dispatch(const std::shared_ptr<spdlog::logger>&);
		~dispatch();

	public:
		dispatch(const dispatch&) = delete;
		dispatch& operator=(const dispatch&) noexcept = delete;

		dispatch(dispatch&&) noexcept = delete;
		dispatch& operator=(dispatch&&) noexcept = delete;

	public:
		[[nodiscard]]
		bool should_close() const;

	private:
		template<SDL_EventType>
		awaitable dispatch_one(SDL_Event);

	public:
		awaitable handle(SDL_Event);

	public:
		template<SDL_EventType, typename type>
		awaitable event(const type&);

		template<SDL_EventType>
		awaitable event();
	};
}
