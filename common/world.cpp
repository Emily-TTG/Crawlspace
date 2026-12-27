#include <crawlspace/common/async.inl>
#include <crawlspace/common/world.hpp>
#include <crawlspace/common/net.hpp>
#include <crawlspace/common/state.hpp>
#include <crawlspace/common/formatter.inl>

namespace crawlspace {
	world::world(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::thread_pool& io_pool,
			boost::asio::thread_pool& asset_pool,
			boost::urls::url&& uri,
			data_source& data,
			std::unique_ptr<asset_registry>&& asset) :
			logger(logger),
			io_pool(io_pool),
			data(data),
			stage(stage::loading),
			asset(std::move(asset)) {

		SPDLOG_LOGGER_INFO(logger, "initiating world load for '{}'...", uri);

		const auto result = data.read(
				std::move(uri),
				collect_handler(std::bind(
						manifest_parser(
								asset_pool,
								std::bind(&world::manifest_ready, this, _1)),
						_1,
						_2)),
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
					// TODO(Emily): Thought there was a native formatter for
					//              error codes?
					result.assume_error().to_string());
		}
	}

	world::~world() = default;

	awaitable world::manifest_ready(
			const boost::outcome_v2::result<manifest_data>& parsed) {

		if(!parsed) {
			// TODO(Emily): Notify failed load.
			co_return;
		}

		manifest = parsed.assume_value();

		// TODO(Emily): Collect load errors for reporting. Should the world
		//              logger just be connected to an additional sink for
		//              user display?
		bool incomplete = false;
		for(auto& value : manifest.sources | std::views::values) {
			auto handler = asset->get_handler(value.format);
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
				continue;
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
