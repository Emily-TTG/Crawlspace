#include <crawlspace/common/allocator.inl>

namespace crawlspace {
	namespace detail {
		inline bool& allocation_reporting() noexcept {
			thread_local bool value = false;
			return value;
		}
	}

	allocation_guard::allocation_guard() noexcept :
			held(!detail::allocation_reporting()) {

		detail::allocation_reporting() = true;
	}

	allocation_guard::~allocation_guard() {
		if(held) detail::allocation_reporting() = false;
	}

	allocation_guard::operator bool() const noexcept {
		return held;
	}

	tracy_memory_resource::tracy_memory_resource(
			const char* pool,
			memory_resource* upstream) noexcept :
			pool(pool),
			upstream(upstream) {}

	tracy_memory_resource::~tracy_memory_resource() = default;

	const char* tracy_memory_resource::get_pool() const noexcept {
		return pool;
	}

	void tracy_memory_resource::discard() const {
		CRAWLSPACE_PROFILE_MEMORY_DISCARD(pool);
	}

	void* tracy_memory_resource::do_allocate(
			const std::size_t size,
			const std::size_t alignment) {

		auto* result = upstream->allocate(size, alignment);

		if(const allocation_guard guard{}; guard) {
			CRAWLSPACE_PROFILE_ALLOC_POOL_CALLSTACK(result, size, pool);
		}

		return result;
	}

	void tracy_memory_resource::do_deallocate(
			void* address,
			const std::size_t size,
			const std::size_t alignment) {

		if(const allocation_guard guard{}; guard) {
			CRAWLSPACE_PROFILE_FREE_POOL_CALLSTACK(address, pool);
		}

		upstream->deallocate(address, size, alignment);
	}

	bool tracy_memory_resource::do_is_equal(
			const memory_resource& other) const noexcept {

		return this == &other;
	}
}
