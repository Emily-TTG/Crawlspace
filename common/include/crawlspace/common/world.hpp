#pragma once

#include <crawlspace/common/allocator.hpp>
#include <crawlspace/common/async.hpp>
#include <crawlspace/common/secure.hpp>
#include <crawlspace/common/url.hpp>

#include <crawlspace/net/web.hpp>

namespace abnf2spirit::mime {
	struct parsed;
}

namespace crawlspace {
	using pool_registry = entt::basic_registry<
			entt::entity,
			pool_allocator<entt::entity>>;

	struct common_state;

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

	struct world_asset {
		std::optional<byte_buffer> buffer;
		protocol::blake3_hash hash;
	};

	template<typename child>
	class world {
	protected:
		enum class stage {
			loading,
			ready
		};

	protected:
		std::shared_ptr<spdlog::logger> logger;
		boost::asio::thread_pool& io_pool;

		[[maybe_unused]]
		common_state& state;

		[[maybe_unused]]
		stage stage;

		pool_registry registry;

		concurrent_flat_url_map<std::shared_future<world_asset>> assets;

	public:
		world(
				common_state&,
				boost::asio::thread_pool&,
				boost::urls::url_view,
				world_arena&);

		~world();

		world(const world&) = delete;
		world& operator=(const world&) noexcept = delete;

		world(world&&) noexcept = delete;
		world& operator=(world&&) noexcept = delete;

	public:
		std::shared_future<world_asset> load_buffered_asset(
				boost::urls::url_view,
				const abnf2spirit::mime::parsed&);

		void load_streamed_asset(boost::urls::url_view);

		void discard_asset(boost::urls::url_view);

	private:
		[[nodiscard]]
		boost::asio::awaitable<std::shared_ptr<web_connection>>
				establish_connection(boost::urls::url_view);
	};
}
