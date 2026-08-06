#include <crawlspace/common/async.inl>

namespace crawlspace {
#ifdef CRAWLSPACE_PROFILING
	namespace {
		/*
		 * A strand runs work inline when it is already running in the calling
		 * thread, so any handler that re-enters its own strand nests one
		 * `execute` inside another. Tracy has no nested fibers: a second enter
		 * silently displaces the first, and the outer scope then leaves a
		 * thread that is no longer running a fiber. Suspend the outer fiber
		 * around the inner one and resume it on the way out instead.
		 */
		struct active_fiber {
			const char* name = nullptr;
			std::int32_t group = profile::group::process;
		};

		thread_local active_fiber current_fiber{};
	}

	profile_fiber::profile_fiber(
			const char* name,
			const std::int32_t group) noexcept :
			previous(current_fiber.name),
			previous_group(current_fiber.group),
			connection(CRAWLSPACE_PROFILE_CONNECTION),
			entered(previous != name) {

		// Tracy identifies a fiber by the address of its name, as do we.
		if(!entered) return;

		if(previous) CRAWLSPACE_PROFILE_FIBER_LEAVE;

		current_fiber = { .name = name, .group = group };
		CRAWLSPACE_PROFILE_FIBER_ENTER_HINT(name, group);
	}

	profile_fiber::~profile_fiber() {
		if(!entered) return;

		current_fiber = { .name = previous, .group = previous_group };

		/*
		 * On-demand drops the enter when nothing was listening for it, so
		 * leaving across a connection boundary would be unbalanced. An enter
		 * with no matching leave is harmless; the reverse is not.
		 */
		if(CRAWLSPACE_PROFILE_CONNECTION != connection) return;

		CRAWLSPACE_PROFILE_FIBER_LEAVE;

		if(previous) {
			CRAWLSPACE_PROFILE_FIBER_ENTER_HINT(previous, previous_group);
		}
	}
#endif

	strand_type make_strand(
			boost::asio::thread_pool& pool,
			const char* name,
			const std::int32_t group) {

#ifdef CRAWLSPACE_PROFILING
		return { base_strand_type(pool.get_executor()), name, group };
#else
		CRAWLSPACE_PROFILE_DISCARD(name, group);
		return base_strand_type(pool.get_executor());
#endif
	}
}
