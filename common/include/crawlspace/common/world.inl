#pragma once

#include <crawlspace/common/async.inl>
#include <crawlspace/common/net.hpp>
#include <crawlspace/common/state.hpp>
#include <crawlspace/common/world.hpp>

namespace crawlspace {
	template<typename child>
	world<child>::world(
			common_state& state,
			boost::asio::thread_pool& io_pool,
			// ReSharper disable once CppPassValueParameterByConstReference
			const boost::urls::url_view world_manifest,
			world_arena& arena) :
			logger(std::make_shared<spdlog::logger>(world_manifest.buffer())),
			io_pool(io_pool),
			state(state),
			stage(stage::loading),
			registry(pool_allocator<entt::entity>{ arena.ecs_resource() }) {

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"world::load",
				profile::color::world);

		CRAWLSPACE_PROFILE_ZONE_TEXT(
				world_manifest.buffer().data(),
				world_manifest.buffer().size());

		SPDLOG_LOGGER_INFO(logger, "initiating world load...");
	}

	template<typename child>
	world<child>::~world() = default;

	// TODO(Emily): This logic can be outlined.
	template<typename child>
	boost::asio::awaitable<std::shared_ptr<web_connection>>
			world<child>::establish_connection(
			// ReSharper disable once CppPassValueParameterByConstReference
			const boost::urls::url_view url) {

		boost::urls::url connection_key = normalize_connection_key(url);

		std::shared_ptr<web_connection> connection{};
		auto emplace_new = [&](auto& pair) {
			connection = std::make_shared<web_connection>(
					logger,
					io_pool);

			pair.second = connection;

			connection->dispatch_connect(
					std::move(connection_key),
					state.config.allow_world_asset_from_local_peer);
		};

		auto existing = [&](auto& pair) {
			if(pair.second.expired()) emplace_new(pair);
			else connection = std::shared_ptr(pair.second);
		};

		state.web_connections.try_emplace_and_visit(
				connection_key,
				emplace_new,
				existing);

		co_return connection;
	}

	template<typename child>
	std::shared_future<world_asset> world<child>::load_buffered_asset(
			const boost::urls::url_view path,
			const abnf2spirit::mime::parsed& mime) {

		auto x = coroutine::spawn_future(io_pool, [&] -> awaitable {
			const auto connection = co_await establish_connection(path);
			co_await connection->await_connect();

			co_await connection->get(path, [&](
					const std::span<const std::byte> data,
					const bool terminal) {

			});

			co_return;
		});
	}

	template<typename child>
	// ReSharper disable once CppPassValueParameterByConstReference
	void world<child>::discard_asset(const boost::urls::url_view path) {
		assets.erase(path);
	}
}
