#pragma once

#include <crawlspace/common/allocator.hpp>

namespace crawlspace {
	using pool_registry = entt::basic_registry<
			entt::entity,
			pool_allocator<entt::entity>>;

	class world_arena {
	private:
		mimalloc_memory_resource heap;

#ifdef CRAWLSPACE_PROFILE_ALLOCATIONS
		tracy_memory_resource world_pool;
		tracy_memory_resource ecs_pool;
#endif

	public:
		world_arena();
		~world_arena();

		world_arena(const world_arena&) = delete;
		world_arena& operator=(const world_arena&) noexcept = delete;

		world_arena(world_arena&&) noexcept = delete;
		world_arena& operator=(world_arena&&) noexcept = delete;

	public:
		[[nodiscard]]
		std::pmr::memory_resource* world_resource() noexcept;

		[[nodiscard]]
		std::pmr::memory_resource* ecs_resource() noexcept;

		void collect() const;
	};

	class world {
	private:
		pool_registry registry;

	public:
		explicit world(std::pmr::memory_resource*);
		~world();

		world(const world&) = delete;
		world& operator=(const world&) noexcept = delete;

		world(world&&) noexcept = delete;
		world& operator=(world&&) noexcept = delete;
	};
}
