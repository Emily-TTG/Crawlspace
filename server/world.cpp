#include <crawlspace/server/world.hpp>

/*
 * TODO(Emily): Have the server compute a hash of all referred assets and send
 *              them to the client so it can verify both are at least seeing
 *              the same data.
 */

namespace crawlspace::server {
	server_world::server_world(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::thread_pool& io_pool,
			tbb::task_arena& asset_pool,
			// ReSharper disable once CppPassValueParameterByConstReference
			std::shared_ptr<entt::registry>&& scene,
			std::unique_ptr<asset_registry>&& asset) :
			world(
				logger,
				io_pool,
				asset_pool,
				server_data,
				std::move(scene),
				std::move(asset)) {

		// TODO(Emily): Register web into the data source.
	}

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
