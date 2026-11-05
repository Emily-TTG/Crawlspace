#include <crawlspace/server/state.hpp>
#include <crawlspace/server/world.hpp>

#include <crawlspace/common/net.hpp>
#include <crawlspace/common/world.inl>

#include <crawlspace/net/web.hpp>

namespace crawlspace {
	template class world<server::server_world>;
}

/*
 * TODO(Emily): Have the server compute a hash of all referred assets and send
 *              them to the client so it can verify both are at least seeing
 *              the same data.
 */

namespace crawlspace::server {
	std::shared_ptr<server_world> server_world::create(
			server_state& state,
			boost::asio::thread_pool& io_pool,
			// ReSharper disable once CppPassValueParameterByConstReference
			const boost::urls::url_view world_manifest) {

		auto arena = std::make_unique<world_arena>();

		const auto logger = std::make_shared<spdlog::logger>(
				world_manifest.buffer());

		apply_logger_defaults(logger, state.logger_config);

		auto* world = new server_world(
				state,
				io_pool,
				world_manifest,
				*arena);

		return {
				world,
				[arena = std::move(arena)](
						const server_world* target) mutable {

					delete target;
					arena.reset();
				}
		};
	}

	server_world::server_world(
			server_state& state,
			boost::asio::thread_pool& io_pool,
			// ReSharper disable once CppPassValueParameterByConstReference
			const boost::urls::url_view world_manifest,
			world_arena& arena) :
			world(state.common, io_pool, world_manifest, arena),
			clients(arena.world_resource()) {}

	server_world::~server_world() = default;

	void server_world::add_pending_client(
			const std::shared_ptr<server_session>& session) {

		if(stage == stage::ready) {
			// TODO(Emily): Immediately inform the client that the world is
			//              ready.
		}

		clients.emplace_back(session);
	}
}
