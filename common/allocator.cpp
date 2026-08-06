#include <crawlspace/common/allocator.hpp>

#include <new>

namespace crawlspace {
	namespace detail {
		bool& allocation_reporting() noexcept {
			thread_local bool value = false;
			return value;
		}

		// NOLINTNEXTLINE(*-owning-memory,*-no-new-delete)
		static std::pmr::memory_resource* make_pool(
				[[maybe_unused]] const char* pool,
				const heap_release release) {

			auto* backing = new mimalloc_memory_resource(release);

#ifdef CRAWLSPACE_PROFILE_ALLOCATIONS
			return new tracy_memory_resource(pool, backing);
#else
			return backing;
#endif
		}

		// NOLINTNEXTLINE(*-owning-memory,*-no-new-delete)
		static std::pmr::memory_resource* borrow_pool(
				[[maybe_unused]] const char* pool) {

			auto* backing = new mimalloc_memory_resource();

#ifdef CRAWLSPACE_PROFILE_ALLOCATIONS
			return new tracy_memory_resource(pool, backing);
#else
			return backing;
#endif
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

	mimalloc_memory_resource::mimalloc_memory_resource() noexcept :
			heap(mi_heap_main()),
			release(heap_release::migrate),
			owned(false) {}

	mimalloc_memory_resource::mimalloc_memory_resource(
			const heap_release release) :
			heap(mi_heap_new()),
			release(release),
			owned(true) {

		if(!heap) throw std::bad_alloc();
	}

	mimalloc_memory_resource::mimalloc_memory_resource(
			mi_heap_t* heap) noexcept :
			heap(heap),
			release(heap_release::migrate),
			owned(false) {}

	mimalloc_memory_resource::~mimalloc_memory_resource() {
		if(!owned) return;

		if(release == heap_release::destroy) {
			mi_heap_destroy(heap);
		} else {
			mi_heap_delete(heap);
		}
	}

	mi_heap_t* mimalloc_memory_resource::native_handle() const noexcept {
		return heap;
	}

	bool mimalloc_memory_resource::bulk_release() const noexcept {
		return release == heap_release::destroy;
	}

	void mimalloc_memory_resource::collect(const bool force) const {
		mi_heap_collect(heap, force);
	}

	void* mimalloc_memory_resource::do_allocate(
			const std::size_t size,
			const std::size_t alignment) {

		auto* result = mi_heap_malloc_aligned(heap, size, alignment);
		if(!result) throw std::bad_alloc();

		return result;
	}

	void mimalloc_memory_resource::do_deallocate(
			void* address,
			const std::size_t size,
			const std::size_t alignment) {

		mi_free_size_aligned(address, size, alignment);
	}

	bool mimalloc_memory_resource::do_is_equal(
			const memory_resource& other) const noexcept {

		const auto* resource =
				dynamic_cast<const mimalloc_memory_resource*>(&other);

		return resource && resource->heap == heap;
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

	allocator_scope::allocator_scope() :
			previous(std::pmr::get_default_resource()) {

		mi_option_set(mi_option_show_errors, 1);

#ifdef CRAWLSPACE_PROFILING
		mi_option_set(mi_option_verbose, 1);
#endif

		const auto* probe = new std::byte;
		const bool overridden = mi_any_heap_contains(probe);
		delete probe;

		if(!overridden) {
			throw std::runtime_error("mimalloc override is not active");
		}

#ifdef CRAWLSPACE_PROFILE_ALLOCATIONS
		std::pmr::set_default_resource(pools::general());
#endif
	}

	allocator_scope::~allocator_scope() {
		std::pmr::set_default_resource(previous);
	}

	std::pmr::memory_resource* pools::coroutine() {
		static auto* const resource = detail::make_pool(
				profile::pool::coroutine,
				heap_release::migrate);

		return resource;
	}

	std::pmr::memory_resource* pools::packet() {
		static auto* const resource = detail::make_pool(
				profile::pool::packet,
				heap_release::migrate);

		return resource;
	}

	std::pmr::memory_resource* pools::world() {
		static auto* const resource = detail::make_pool(
				profile::pool::world,
				heap_release::migrate);

		return resource;
	}

	std::pmr::memory_resource* pools::ecs() {
		static auto* const resource = detail::make_pool(
				profile::pool::ecs,
				heap_release::migrate);

		return resource;
	}

	std::pmr::memory_resource* pools::database() {
		static auto* const resource = detail::make_pool(
				profile::pool::database,
				heap_release::migrate);

		return resource;
	}

	std::pmr::memory_resource* pools::general() {
		static auto* const resource = detail::borrow_pool(
				profile::pool::general);

		return resource;
	}
}
