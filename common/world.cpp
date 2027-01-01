#include <crawlspace/common/async.inl>
#include <crawlspace/common/error.hpp>
#include <crawlspace/common/world.hpp>
#include <crawlspace/common/net.hpp>
#include <crawlspace/common/state.hpp>
#include <crawlspace/common/formatter.inl>

#include <boost/asio/as_tuple.hpp>

namespace crawlspace {
	world::world(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::thread_pool& io_pool,
			tbb::task_arena& asset_pool,
			data_source& data,
			std::shared_ptr<entt::registry>&& scene,
			std::unique_ptr<asset_registry>&& asset) :
			logger(logger),
			io_pool(io_pool),
			asset_pool(asset_pool),
			hash{},
			data(data),
			stage(stage::loading),
			scene(std::move(scene)),
			asset(std::move(asset)) {}

	world::~world() = default;

	awaitable_error world::load(
			boost::urls::url uri,
			std::optional<fu2::unique_function<collect_hash>>&& hash) {

		// TODO(Emily): Could be kind of fun to support just directly loading
		//              up a remote glTF as a world. Also maybe integrated
		//              support for old/dead formats if we support ingest
		//              such as old VRML (Digital Space Traveller flavour
		//              as well) and Worlds.com.
		SPDLOG_LOGGER_INFO(logger, "initiating world load for '{}'...", uri);

		// TODO(Emily): Work out how to nicely pull fragments like `completion`
		//              +`close_guard` out of line. We should replace a lot of
		//              petty completion usage with channels.
		const auto completion = std::make_shared<completion_channel>(
				co_await boost::asio::this_coro::executor,
				1);

		auto close_guard = std::shared_ptr<void>(
				nullptr,
				[completion](auto) { completion->close(); });

		auto parse = [
				parser = manifest_parser(
						asset_pool,
						std::bind_front<&world::manifest_ready>(this)),
				completion,
				close_guard = std::move(close_guard)](
				const std::span<const std::byte> bytes,
				const collect_result collected) mutable -> awaitable_error {

			const auto error = co_await parser(bytes, collected);
			completion->try_send(error);
			co_return error;
		};

		const auto result = data.read(
				std::move(uri),
				collect(std::move(parse), std::move(hash)),
				// TODO(Emily): Would be nice to have constexpr or literal.
				abnf2spirit::mime::parse("application/json").value(),
				{
						.chunk_ceiling = 0,
						.strategy = read_strategy::whole,
						.region = std::nullopt
				});

		// TODO(Emily): How do we mark a world as invalid and kick it off the
		//              location provider.
		if(!result) {
			SPDLOG_LOGGER_ERROR(
					logger,
					"failed to dispatch read for world manifest: {}",
					result.assume_error());

			co_return result.assume_error();
		}

		const auto [ error ] = co_await completion->async_receive(
				boost::asio::as_tuple(boost::asio::use_awaitable));

		co_return error;
	}

	awaitable world::manifest_ready(
			const boost::outcome_v2::result<manifest_data>& parsed) {

		if(!parsed) {
			// TODO(Emily): Notify failed load.
			co_return;
		}

		manifest = parsed.assume_value();

		// TODO(Emily): Collect load errors for reporting. Should the world
		//              logger just be connected to an additional sink for user
		//              display?
		// TODO(Emily): Failures do not bubble up from actual handler failures.
		//              This may need an extra callback to be set into the
		//              asset registry to report load state. Also needed for
		//              assets which are required before scene realization.
		bool incomplete = false;
		for(auto& value : manifest.sources | std::views::values) {
			// TODO(Emily): This needs to take the asset pool.
			auto handler = asset->get_handler(value.source, value.format);
			if(!handler) {
				SPDLOG_LOGGER_WARN(
						logger,
						"unable to resolve handler for '{}' ({})",
						value.source,
						value.format);

				incomplete = true;
				continue;
			}

			const auto result = data.read(
					std::move(value.source),
					std::move(handler.assume_value().handler),
					value.format,
					handler.assume_value().info);

			if(!result) {
				SPDLOG_LOGGER_WARN(
						logger,
						"unable to resolve handler for '{}' ({})",
						value.source,
						value.format);

				incomplete = true;
			}
		}

		if(incomplete && manifest.metadata.config.reject_incomplete_load) {
			SPDLOG_LOGGER_ERROR(
					logger,
					"load was incomplete and world does not allow incomplete "
					"execution ('reject-incomplete-load: true')");

			// TODO(Emily): Notify failed load.
			co_return;
		}

		co_return;
	}
	// TODO(Emily): This logic can be outlined.
	/*
	boost::asio::awaitable<std::shared_ptr<web_connection>>
			world::establish_connection(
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
	*/
}
