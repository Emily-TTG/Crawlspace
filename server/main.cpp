#include <crawlspace/server/console.hpp>
#include <crawlspace/server/database.hpp>
#include <crawlspace/server/server.hpp>
#include <crawlspace/server/sinks.inl>

#include <abnf2spirit/mime.hpp>

#include <boost/asio/thread_pool.hpp>

#include <isocline.h>

#include <sodium.h>

#include <tbb/task_scheduler_observer.h>

namespace crawlspace::server {
	// ReSharper disable once CppUseInternalLinkage
	class null_world_location_provider : public world_location_provider {
	public:
		boost::outcome_v2::result<std::optional<boost::urls::url>>
				world_location(boost::urls::url_view) override;

		boost::outcome_v2::result<void> post_location(
				boost::urls::url_view) override;
	};

	boost::outcome_v2::result<std::optional<boost::urls::url>>
			null_world_location_provider::world_location(
			boost::urls::url_view) {

		return { std::nullopt };
	}

	boost::outcome_v2::result<void> null_world_location_provider::post_location(
			boost::urls::url_view) {

		return boost::outcome_v2::success();
	}
}

int main() {
	using namespace crawlspace;

	ic_init(false);
	ic_set_history(nullptr, -1);

	if(sodium_init() == -1) {
		throw std::runtime_error("failed to initialize libsodium");
	}

	std::array<std::shared_ptr<spdlog::sinks::sink>, 1> sinks{
			std::make_shared<server::isocline_sink_mt>(),
	};

	const auto hardware_concurrency = static_cast<int>(
			std::thread::hardware_concurrency());

	const auto io_threads = std::max<int>(hardware_concurrency / 4, 1);

	boost::asio::thread_pool io_pool(io_threads);

	constexpr auto pattern =
			R"(\[%Y-%m-%d %H:%M:%S.%e] \[%n] \[%l] \[%@] %!: %v)";

	const auto generic_thread_count = std::max<int>(
			hardware_concurrency - io_threads,
			1);

	server::server_state state{
			.common = {
					.config = {
							.allow_world_asset_from_local_peer = true,
							.register_filesystem_data_source = std::nullopt
					},
					.generic_pool = tbb::task_arena(generic_thread_count),
					.uuid_generator = {},
					.data = {},
					.web_connections = {}
			},
			.logger_config = {
					.sinks = sinks,
					.pattern = pattern
			},
			// TODO(Emily): Config file and environment override loading.
			.config = {
					.proxy_base = std::nullopt
			},
			.database = {},
			.worlds = {},
			.sessions = {},
			.world_location = std::make_unique<
					server::null_world_location_provider>()
	};

	state.database = std::make_unique<server::database>(
			io_pool,
			state,
			"crawlspace.db");

	server::server server(io_pool, state, protocol::port, io_threads);
	server.listen();

	server::console console(io_pool, state, server);
	console.start();

	io_pool.join();
}
