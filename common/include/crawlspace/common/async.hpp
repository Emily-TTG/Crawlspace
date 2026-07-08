#pragma once

#include <boost/asio/co_spawn.hpp>
#include <boost/asio/bind_allocator.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/recycling_allocator.hpp>
#include <boost/asio/use_awaitable.hpp>

namespace crawlspace {
	class coroutine {
	private:
		static auto spawn(
				auto&& executor,
				auto&& awaitable,
				auto&& constraint) {

			return boost::asio::co_spawn(
					std::forward<decltype(executor)>(executor),
					std::forward<decltype(awaitable)>(awaitable),
					boost::asio::bind_allocator(
							boost::asio::recycling_allocator<void>{},
							std::forward<decltype(constraint)>(constraint)));
		}

	public:
		static auto spawn_awaitable(auto&& executor, auto&& awaitable) {
			return spawn(
					std::forward<decltype(executor)>(executor),
					std::forward<decltype(awaitable)>(awaitable),
					boost::asio::use_awaitable);
		}

		static auto spawn_detached(auto&& executor, auto&& awaitable) {
			return spawn(
					std::forward<decltype(executor)>(executor),
					std::forward<decltype(awaitable)>(awaitable),
					boost::asio::detached);
		}
	};
}
