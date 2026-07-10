#pragma once

#include <boost/asio/awaitable.hpp>

#include <tbb/task_arena.h>

namespace crawlspace {
	class coroutine {
	private:
		template<
				typename executor_type,
				typename awaitable_type,
				typename constraint_type>
		static auto spawn(
				executor_type&&,
				awaitable_type&&,
				constraint_type&&);

	public:
		template<typename executor_type, typename awaitable_type>
		static auto spawn_awaitable(executor_type&&, awaitable_type&&);

		template<typename executor_type, typename awaitable_type>
		static void spawn_detached(executor_type&&, awaitable_type&&);

		template<typename result, typename callable>
		static boost::asio::awaitable<result> dispatch_arena(
				tbb::task_arena&,
				callable&&);
	};
}
