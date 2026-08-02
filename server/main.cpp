#include <crawlspace/server/console.hpp>
#include <crawlspace/server/database.hpp>
#include <crawlspace/server/server.hpp>
#include <crawlspace/server/sinks.inl>

#include <abnf2spirit/mime.hpp>

#include <boost/asio/thread_pool.hpp>

#include <isocline.h>

#include <sodium.h>

namespace crawlspace::server {
	class null_web_proxy : public web_proxy_provider {
	public:
		boost::urls::url proxy_url(boost::urls::url_view) override;
	};

	boost::urls::url null_web_proxy::proxy_url(
			const boost::urls::url_view view) {

		return { view };
	}
}


int main() {
	ic_init(false);
	ic_set_history(nullptr, -1);

	if(sodium_init() == -1) {
		throw std::runtime_error("failed to initialize libsodium");
	}

	std::array<std::shared_ptr<spdlog::sinks::sink>, 1> sinks{
			std::make_shared<crawlspace::server::isocline_sink_mt>()
	};

	const auto io_threads = std::max(
			std::thread::hardware_concurrency() / 4zu,
			1zu);

	boost::asio::thread_pool io_pool(io_threads);

	constexpr auto pattern =
			R"(\[%Y-%m-%d %H:%M:%S.%e] \[%n] \[%l] \[%@] %!(): %v)";

	crawlspace::server::server_state state{
			.generic_pool = tbb::task_arena(std::max<int>(
					std::thread::hardware_concurrency() - io_threads,
					1)),

			.config = {
					.sinks = sinks,
					.pattern = pattern
			},

			.database = {},
			.loaded_worlds = {},
			.client_worlds = {},
			.sessions = {},
			.uuid_generator = {},
			.web_proxy = std::make_unique<crawlspace::server::null_web_proxy>()
	};

	state.database = std::make_unique<crawlspace::server::database>(
			io_pool,
			state,
			"crawlspace.db");

	crawlspace::server::server server(io_pool, state, 2424, io_threads);
	server.listen();

	crawlspace::server::console console(io_pool, state, server);
	console.start();

	io_pool.join();
}
