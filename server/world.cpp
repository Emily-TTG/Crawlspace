#include <crawlspace/server/state.hpp>
#include <crawlspace/server/world.hpp>

#include <crawlspace/common/net.hpp>

#include <crawlspace/net/web.hpp>

namespace crawlspace::server {
	std::shared_ptr<server_world> server_world::create(
			server_state& state,
			boost::asio::thread_pool& io_pool,
			// ReSharper disable once CppPassValueParameterByConstReference
			const boost::urls::url_view world_manifest) {

		auto arena = std::make_unique<world_arena>();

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
			world(arena.ecs_resource()),
			logger(std::make_shared<spdlog::logger>(world_manifest.buffer())),
			state(state),
			stage(stage::loading),
			clients(arena.world_resource()) {

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"world::load",
				profile::color::world);

		CRAWLSPACE_PROFILE_ZONE_TEXT(
				world_manifest.buffer().data(),
				world_manifest.buffer().size());

		apply_logger_defaults(logger, state.logger_config);

		SPDLOG_LOGGER_INFO(logger, "initiating world load...");

		boost::urls::url connection_key = normalize_connection_key(
				world_manifest);

		// TODO(Emily): Request routing via. proxy should be handled in here.

		std::shared_ptr<web_connection> connection{};
		state.common.web_connections.try_emplace_and_visit(
				connection_key,
				[&](auto& pair) {
					pair.second = std::make_shared<web_connection>(
							logger,
							io_pool);

					connection = pair.second;

					connection->dispatch_connect(
							std::move(connection_key),
							state.config.allow_world_asset_from_local_peer);
				},
				[&](auto& pair) {
					connection = pair.second;
				});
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

	protocol::blake3_hash server_world::hash() const {
		return manifest_hash;
	}

	// ReSharper disable once CppPassValueParameterByConstReference
	boost::urls::url normalize_world_key(const boost::urls::url_view base) {
		boost::urls::url key;

		key.set_scheme_id(base.scheme_id());
		key.set_encoded_host(base.encoded_host());
		key.set_port_number(
				base.has_port() ?
				base.port_number() :
				boost::urls::default_port(base.scheme_id()));

		key.normalize();

		return key;
	}
}
