#pragma once

#include <crawlspace/common/allocator.hpp>
#include <crawlspace/common/async.hpp>

#include <boost/asio/co_spawn.hpp>
#include <boost/asio/bind_allocator.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/recycling_allocator.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/asio/use_future.hpp>

namespace crawlspace {
#ifdef CRAWLSPACE_PROFILING
	template<typename inner>
	profiled_executor<inner>::profiled_executor(
			inner executor,
			const char* fiber,
			const std::int32_t group) noexcept :
			executor(std::move(executor)),
			fiber(fiber),
			group(group) {}

	template<typename inner>
	template<typename property>
	requires boost::asio::can_query_v<const inner&, property>
	decltype(auto) profiled_executor<inner>::query(const property& value) const {
		return boost::asio::query(executor, value);
	}

	template<typename inner>
	template<typename property>
	requires boost::asio::can_require_v<const inner&, property>
	auto profiled_executor<inner>::require(const property& value) const {
		auto required = boost::asio::require(executor, value);

		return profiled_executor<decltype(required)>(
				std::move(required),
				fiber,
				group);
	}

	template<typename inner>
	template<typename property>
	requires boost::asio::can_prefer_v<const inner&, property>
	auto profiled_executor<inner>::prefer(const property& value) const {
		auto preferred = boost::asio::prefer(executor, value);

		return profiled_executor<decltype(preferred)>(
				std::move(preferred),
				fiber,
				group);
	}

	template<typename inner>
	template<typename function>
	void profiled_executor<inner>::execute(function&& work) const {
		executor.execute(
				[work = std::forward<function>(work),
						fiber = fiber,
						group = group]() mutable {

					const profile_fiber scope(fiber, group);
					std::move(work)();
				});
	}

	template<typename inner>
	bool profiled_executor<inner>::operator==(
			const profiled_executor& other) const noexcept {

		return executor == other.executor && fiber == other.fiber;
	}
#endif

	template<
			typename executor_type,
			typename awaitable_type,
			typename constraint_type>
	auto coroutine::spawn(
					executor_type&& executor,
					awaitable_type&& awaitable,
					constraint_type&& constraint) {

		return boost::asio::co_spawn(
				std::forward<decltype(executor)>(executor),
				std::forward<decltype(awaitable)>(awaitable),
				boost::asio::bind_allocator(
						boost::asio::recycling_allocator<void>{},
						std::forward<decltype(constraint)>(constraint)));
	}

	template<typename executor_type, typename awaitable_type>
	auto coroutine::spawn_awaitable(
			executor_type&& executor,
			awaitable_type&& awaitable) {

		return spawn(
				std::forward<executor_type>(executor),
				std::forward<awaitable_type>(awaitable),
				boost::asio::use_awaitable);
	}

	template<typename executor_type, typename awaitable_type>
	void coroutine::spawn_detached(
			executor_type&& executor,
			awaitable_type&& awaitable) {

		spawn(
				std::forward<executor_type>(executor),
				std::forward<awaitable_type>(awaitable),
				boost::asio::detached);
	}

	template<typename executor_type, typename awaitable_type>
	auto coroutine::spawn_future(
			executor_type&& executor,
			awaitable_type&& awaitable) {

		return spawn(
				std::forward<executor_type>(executor),
				std::forward<awaitable_type>(awaitable),
				boost::asio::use_future);
	}

	template<typename result, typename callable>
	boost::asio::awaitable<result> coroutine::dispatch_arena(
			tbb::task_arena& arena,
			callable&& work) {

		auto wrapper = [&arena, work = std::forward<callable>(work)](
				auto handler) mutable {

			auto executor = boost::asio::get_associated_executor(handler);
			auto work_guard = boost::asio::make_work_guard(executor);

			auto inner = [
					handler = std::move(handler),
					work_guard = std::move(work_guard),
					work = std::move(work)]() mutable {

				auto value = work();
				// ReSharper disable once CppDeclarationHidesUncapturedLocal
				auto executor = work_guard.get_executor();

				auto post = [
						handler = std::move(handler),
						work = std::move(work_guard),
						value = std::move(value)]() mutable {

					std::move(handler)(std::move(value));
				};

				auto boxed = std::allocate_shared<decltype(post)>(
						pool_allocator<decltype(post)>{ pools::coroutine() },
						std::move(post));

				boost::asio::post(
						executor,
						boost::asio::bind_allocator(
								boost::asio::recycling_allocator<void>{},
								[boxed] { (*boxed)(); }));
			};

			auto boxed = std::allocate_shared<decltype(inner)>(
					pool_allocator<decltype(inner)>{ pools::coroutine() },
					std::move(inner));

			arena.enqueue([boxed] { (*boxed)(); });
		};

		co_return co_await boost::asio::async_initiate<
				decltype(boost::asio::use_awaitable),
				void(result)>(wrapper, boost::asio::use_awaitable);
	}
}
