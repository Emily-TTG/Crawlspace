#pragma once

#include <crawlspace/common/allocator.hpp>
#include <crawlspace/common/async.hpp>
#include <crawlspace/common/secure.hpp>
#include <crawlspace/common/url.hpp>

#include <crawlspace/net/web.hpp>

namespace abnf2spirit::mime {
	struct parsed;
}

// TODO(Emily): Dynamic element replication rate client-authoritative 
//              replication rate or dynamic based on connection conditions.
//              Dynamic Body hard cap on contact pairs per world.

// TODO(Emily): On world load, the server gives the client a base
//              proxy URL for requests, and begins its own internal proxied
//              load of required assets. The fetcher receives a request to
//              `{proxy-base}/{world-manfiest-hash}/{asset-hash}`, checks the
//              global world directory for the world manifest hash, then allows
//              requests to flow through while doing relevant content scanning.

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

	template<typename>
	class world {
	private:
		using asset_stream_handler = awaitable(world_asset&, std::span<const std::byte>);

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

		std::shared_future<world_asset> world_manifest;

		// TODO(Emily): Fixup future handling this is quite janky.
		concurrent_flat_url_map<std::shared_future<world_asset>> assets;

	public:
		world(
				common_state&,
				boost::asio::thread_pool&,
				boost::urls::url,
				world_arena&);

		~world();

		world(const world&) = delete;
		world& operator=(const world&) noexcept = delete;

		world(world&&) noexcept = delete;
		world& operator=(world&&) noexcept = delete;

	public:
		// TODO(Emily): Future management is fixed these should return the
		//              emplaced future via. a result.
		void load_buffered_asset(boost::urls::url_view);

		// TODO(Emily): URL copying down the chain from here to the web
		//              connection is a bit overzealous.
		void load_streamed_asset(
				boost::urls::url,
				fu2::unique_function<asset_stream_handler>);

		[[nodiscard]]
		std::optional<std::shared_future<world_asset>> get_asset(boost::urls::url_view);

		const world_asset& get_world_manifest() const;

		void discard_asset(boost::urls::url_view);

	private:
		[[nodiscard]]
		boost::asio::awaitable<std::shared_ptr<web_connection>>
				establish_connection(boost::urls::url_view);
	};
}
