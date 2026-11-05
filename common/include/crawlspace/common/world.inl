#pragma once

#include <crawlspace/common/async.inl>
#include <crawlspace/common/net.hpp>
#include <crawlspace/common/formatter.inl>
#include <crawlspace/common/state.hpp>
#include <crawlspace/common/world.hpp>

namespace crawlspace {
	template<typename child>
	world<child>::world(
			common_state& state,
			boost::asio::thread_pool& io_pool,
			// ReSharper disable once CppPassValueParameterByConstReference
			const boost::urls::url manifest,
			world_arena& arena) :
			logger(std::make_shared<spdlog::logger>(manifest.buffer())),
			io_pool(io_pool),
			state(state),
			stage(stage::loading),
			registry(pool_allocator<entt::entity>{ arena.ecs_resource() }) {

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"world::load",
				profile::color::world);

		CRAWLSPACE_PROFILE_ZONE_TEXT(
				manifest.buffer().data(),
				manifest.buffer().size());

		SPDLOG_LOGGER_INFO(logger, "initiating world load...");

		load_buffered_asset(manifest);
		world_manifest = get_asset(manifest).value();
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
	void world<child>::load_buffered_asset(
			// ReSharper disable once CppPassValueParameterByConstReference
			const boost::urls::url_view path) {

		load_streamed_asset(path, [](
				world_asset& asset,
				const std::span<const std::byte> data) -> awaitable {

			if(!asset.buffer) asset.buffer = byte_buffer{};

			asset.buffer->append_range(data);
			co_return;
		});
	}

	template<typename child>
	void world<child>::load_streamed_asset(
			// ReSharper disable once CppPassValueParameterByConstReference
			const boost::urls::url path,
			fu2::unique_function<asset_stream_handler> handler) {

		// TODO(Emily): Worth re-using hasher via. `_reset`?
		// TODO(Emily): Do we need keyed hashes?
		blake3_hasher hasher{};
		world_asset asset{};

		const auto get_handler = [&](
				const std::span<const std::byte> data,
				const bool,
				abnf2spirit::mime::parsed) -> awaitable {

			blake3_hasher_update(
					&hasher,
					data.data(),
					data.size());

			// TODO(Emily): Should automatically feed forward to relevant format.
			// TODO(Emily): Need to propagate EH.
			co_await handler(asset, data);
		};

		assets.try_emplace_and_visit(
				path,
				[&](auto& pair) {
					pair.second = coroutine::spawn_future(
							io_pool,
							[&] -> boost::asio::awaitable<world_asset> {
								blake3_hasher_init(&hasher);

								const auto connection =
										co_await establish_connection(path);

								co_await connection->await_connect();

								auto get_result = co_await connection->get(path, get_handler);

								boost::system::error_code error{};
								if(!get_result) {
									error = get_result.assume_error();

								fail:
									SPDLOG_LOGGER_ERROR(
											logger,
											"failed to fetch asset '{}': {}",
											path,
											error.to_string());

									// TODO(Emily): Defer to default asset for type.
									co_return world_asset{
											.buffer = std::nullopt,
											.hash = {}
									};
								}

								blake3_hasher_finalize(
										&hasher,
										reinterpret_cast<uint8_t*>(asset.hash.data()),
										asset.hash.size());

								// TODO(Emily): Really bad sequencing this future
								//              should be the top level. The actual
								//              processing time from connection
								//              off-the-wire to asset processing.
								error = get_result.assume_value().get();
								goto fail;

								co_return asset;
							});
				},
				[](auto&) {});
	}

	template<typename child>
	// ReSharper disable once CppPassValueParameterByConstReference
	std::optional<std::shared_future<world_asset>> world<child>::get_asset(
			const boost::urls::url_view path) {

		std::optional<std::shared_future<world_asset>> result = std::nullopt;
		assets.cvisit(path, [&result](const auto pair) { result = pair.second; });
		return result;
	}

	template<typename child>
	const world_asset& world<child>::get_world_manifest() const {
		return world_manifest.get();
	}

	template<typename child>
	// ReSharper disable once CppPassValueParameterByConstReference
	void world<child>::discard_asset(const boost::urls::url_view path) {
		assets.erase(path);
	}
}
