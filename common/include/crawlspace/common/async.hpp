#pragma once

#include <crawlspace/common/profile.hpp>

#include <boost/asio/awaitable.hpp>
#include <boost/asio/prefer.hpp>
#include <boost/asio/query.hpp>
#include <boost/asio/require.hpp>
#include <boost/asio/strand.hpp>
#include <boost/asio/thread_pool.hpp>

#include <oneapi/tbb/task_arena.h>

namespace crawlspace {
	using base_strand_type = boost::asio::strand<
			boost::asio::thread_pool::executor_type>;

#ifdef CRAWLSPACE_PROFILING
	class profile_fiber {
	private:
		const char* previous;
		std::int32_t previous_group;
		std::uint64_t connection;
		bool entered;

	public:
		profile_fiber(const char*, std::int32_t) noexcept;
		~profile_fiber();

		profile_fiber(const profile_fiber&) = delete;
		profile_fiber& operator=(const profile_fiber&) noexcept = delete;

		profile_fiber(profile_fiber&&) noexcept = delete;
		profile_fiber& operator=(profile_fiber&&) noexcept = delete;
	};

	template<typename inner>
	class profiled_executor {
	private:
		inner executor;

		const char* fiber;
		std::int32_t group;

	public:
		profiled_executor(inner, const char*, std::int32_t) noexcept;

	public:
		template<typename property>
		requires boost::asio::can_query_v<const inner&, property>
		[[nodiscard]]
		decltype(auto) query(const property&) const;

		template<typename property>
		requires boost::asio::can_require_v<const inner&, property>
		[[nodiscard]]
		auto require(const property&) const;

		template<typename property>
		requires boost::asio::can_prefer_v<const inner&, property>
		[[nodiscard]]
		auto prefer(const property&) const;

		template<typename function>
		void execute(function&&) const;

		[[nodiscard]]
		bool operator==(const profiled_executor&) const noexcept;
	};

	using strand_type = profiled_executor<base_strand_type>;
#else
	using strand_type = base_strand_type;
#endif

	[[nodiscard]]
	strand_type make_strand(
			boost::asio::thread_pool&,
			const char* = "",
			std::int32_t = profile::group::process);

	using awaitable = boost::asio::awaitable<void>;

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
		template<typename result, typename callable>
		[[nodiscard]]
		static boost::asio::awaitable<result> dispatch_arena(
				tbb::task_arena&,
				callable&&);
	};
}
