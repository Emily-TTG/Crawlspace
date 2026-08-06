#include <crawlspace/server/console.hpp>
#include <crawlspace/server/database.hpp>
#include <crawlspace/server/server.hpp>
#include <crawlspace/server/sinks.inl>

#include <crawlspace/common/allocator.hpp>
#include <crawlspace/common/profile.hpp>
#include <crawlspace/common/sinks.inl>

#include <abnf2spirit/mime.hpp>

#include <boost/asio/thread_pool.hpp>

#include <isocline.h>

#include <sodium.h>

#include <tbb/task_scheduler_observer.h>

namespace crawlspace::server {
	// ReSharper disable once CppUseInternalLinkage
	class arena_observer final : public tbb::task_scheduler_observer {
	public:
		explicit arena_observer(tbb::task_arena& arena) :
				task_scheduler_observer(arena) {

			observe(true);
		}

		void on_scheduler_entry(bool) override {
			profile::name_current_thread("tbb generic", profile::group::generic);
		}
	};

	// ReSharper disable once CppUseInternalLinkage
	class null_web_proxy_provider : public web_proxy_provider {
	public:
		boost::outcome_v2::result<boost::urls::url> proxy_url(
				boost::urls::url_view) override;
	};

	// ReSharper disable once CppUseInternalLinkage
	class null_world_location_provider : public world_location_provider {
	public:
		boost::outcome_v2::result<std::optional<boost::urls::url>>
				world_location(boost::urls::url_view) override;
	};

	boost::outcome_v2::result<boost::urls::url>
			null_web_proxy_provider::proxy_url(
			const boost::urls::url_view url) {

		return { url };
	}

	boost::outcome_v2::result<std::optional<boost::urls::url>>
			null_world_location_provider::world_location(
			boost::urls::url_view) {

		return { std::nullopt };
	}
}

int main() {
	using namespace crawlspace;

	const allocator_scope allocator_scope{};

	ic_init(false);
	ic_set_history(nullptr, -1);

	if(sodium_init() == -1) {
		throw std::runtime_error("failed to initialize libsodium");
	}

	profile::describe_program("crawlspace-server");

	std::array<std::shared_ptr<spdlog::sinks::sink>, 2> sinks{
			std::make_shared<server::isocline_sink_mt>(),
			std::make_shared<profile_sink_mt>()
	};

	const auto hardware_concurrency = static_cast<int>(
			std::thread::hardware_concurrency());

	const auto io_threads = std::max<int>(hardware_concurrency / 4, 1);

	boost::asio::thread_pool io_pool(io_threads);

	constexpr auto pattern =
			R"(\[%Y-%m-%d %H:%M:%S.%e] \[%n] \[%l] \[%@] %!(): %v)";

	const auto generic_thread_count = std::max<int>(
			hardware_concurrency - io_threads,
			1);

	server::server_state state{
			.generic_pool = tbb::task_arena(generic_thread_count),
			.logger_config = {
					.sinks = sinks,
					.pattern = pattern
			},
			.config = {
					.allow_world_asset_from_local_peer = true
			},
			.database = {},
			.worlds = server::world_map(pools::general()),
			.sessions = server::session_map(pools::general()),
			.uuid_generator = {},
			.web_proxy = std::make_unique<server::null_web_proxy_provider>(),
			.world_location = std::make_unique<server::null_world_location_provider>(),
			.web_connections = server::web_connection_map(pools::general())
	};

	server::arena_observer arena_observer(state.generic_pool);

	profile::describe(std::format("io threads: {}", io_threads));
	profile::describe(std::format(
			"generic threads: {}",
			generic_thread_count));

	profile::describe(std::format("datagram concurrency: {}", io_threads));
	profile::describe(std::format("listen port: {}", protocol::port));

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
