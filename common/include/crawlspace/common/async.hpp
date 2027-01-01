#pragma once

#include <boost/asio/awaitable.hpp>
#include <boost/asio/strand.hpp>
#include <boost/asio/thread_pool.hpp>
#include <boost/asio/experimental/concurrent_channel.hpp>

#include <tbb/task_arena.h>

namespace crawlspace {
	using strand_type = boost::asio::strand<
			boost::asio::thread_pool::executor_type>;

	using awaitable = boost::asio::awaitable<void>;
	using awaitable_error = boost::asio::awaitable<boost::system::error_code>;

	using completion_channel = boost::asio::experimental::concurrent_channel<
			void(boost::system::error_code)>;

	// TODO(Emily): Spawn into memory pools.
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
		// TODO(Emily): As-is the top of spawns cause exceptions to be dropped
		//              from coro exec.
		template<typename executor_type, typename awaitable_type>
		[[nodiscard]]
		static auto spawn_awaitable(executor_type&&, awaitable_type&&);

		template<typename executor_type, typename awaitable_type>
		static void spawn_detached(executor_type&&, awaitable_type&&);

		template<typename executor_type, typename awaitable_type>
		[[nodiscard]]
		static auto spawn_future(executor_type&&, awaitable_type&&);

		// TODO(Emily): If the TBB work throws, it gets silently eaten.
		// TODO(Emily): `tbb::task_scheduler_observer` for the TBB pool.
		template<typename result, typename callable>
		[[nodiscard]]
		static boost::asio::awaitable<result> dispatch_arena(
				tbb::task_arena&,
				callable&&);

		// Yields control flow back to the local execution context and checks
		// for cancellation.
		static boost::asio::awaitable<bool> yield();
	};
}
