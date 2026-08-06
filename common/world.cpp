#include <crawlspace/common/world.hpp>

namespace crawlspace {
	world_arena::world_arena() :
			heap(heap_release::migrate)
#ifdef CRAWLSPACE_PROFILE_ALLOCATIONS
			,
			world_pool(profile::pool::world, &heap),
			ecs_pool(profile::pool::ecs, &heap)
#endif
			{}

	world_arena::~world_arena() = default;

	std::pmr::memory_resource* world_arena::world_resource() noexcept {
#ifdef CRAWLSPACE_PROFILE_ALLOCATIONS
		return &world_pool;
#else
		return &heap;
#endif
	}

	std::pmr::memory_resource* world_arena::ecs_resource() noexcept {
#ifdef CRAWLSPACE_PROFILE_ALLOCATIONS
		return &ecs_pool;
#else
		return &heap;
#endif
	}

	void world_arena::collect() const {
		heap.collect();
	}

	world::world(std::pmr::memory_resource* resource) :
			registry(pool_allocator<entt::entity>{ resource }) {}

	world::~world() = default;
}
