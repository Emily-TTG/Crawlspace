#pragma once

#include <crawlspace/common/async.hpp>
#include <crawlspace/common/secure.hpp>
#include <crawlspace/common/url.hpp>

#include <../../../platform/native/include/crawlspace/common/web.hpp>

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

// TODO(Emily): Greater filesystem sandboxing with:
//              Linux:
//				- Use `openat2(dirfd, rel, RESOLVE_BENEATH | RESOLVE_NO_MAGICLINKS | RESOLVE_NO_SYMLINKS)`
//				  for enforcing the relative bounding.
//              - `landlock_restrict_self` and associated calls for
//                general net/IO controls.
//              - `seccomp` filtering.
//              FreeBSD:
//              - Capsicum `cap_enter`/`cap_rights_limit` (probably
//                needs per-world process isolation as it's very
//                strict -- though we probably want that anyway
//                long-term).
//              macOS (Not a particularly serious deployment target):
//              - `sandbox_init`/Seatbelt are deprecated but allegedly still
//                 work.
//              - `fcntl(fd, F_GETPATH)` for post-open path verification.
//              Windows:
//              - `CreateAppContainerProfile` and `PROC_THREAD_ATTRIBUTE_SECURITY_CAPABILITIES`
//                from a parent launcher process.
//              - `SetProcessMitigationPolicy(PROCESS_CREATION_CHILD_PROCESS_RESTRICTED ...)`.
//              - `NtCreateFile()` w/ `RootDirectory = base`,
//                `OBJ_DONT_REPARSE`+`FILE_FLAG_OPEN_REPARSE_POINT`.
//              - `GetFinalPathNameByHandle` equiv. `F_GETPATH`.
//              - NB: On Windows we need to cleanse paths of garbage signifiers
//              like drive letters, NT paths, old devices, network device names
//              etc.
//              And all the top level system-specific deployment
//              handling.

namespace crawlspace {
	struct common_state;

	struct world_asset { // NOLINT(*-pro-type-member-init)
		std::optional<std::vector<std::byte>> buffer;
		protocol::blake3_hash hash;
	};

	// TODO(Emily): Give world a sanctioned memory cap, gracefully OOM and hand
	//              back the failure. Allow creator to audit memory impact of
	//              asset set.
	template<typename>
	class world {
	private:
		using asset_stream_handler = awaitable(
				world_asset&,
				std::span<const std::byte>);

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

		entt::registry registry;

		std::shared_future<world_asset> world_manifest;

		// TODO(Emily): Fixup future handling this is quite janky.
		concurrent_flat_url_map<std::shared_future<world_asset>> assets;

	public:
		world(
				common_state&,
				boost::asio::thread_pool&,
				boost::urls::url);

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
