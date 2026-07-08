#include <crawlspace/server/console.hpp>
#include <crawlspace/server/database.hpp>
#include <crawlspace/server/server.hpp>
#include <crawlspace/server/sinks.inl>

#include <boost/asio/io_context.hpp>

#include <isocline.h>

int main() {
	ic_init(false);
	ic_set_history(nullptr, -1);

	std::array<std::shared_ptr<spdlog::sinks::sink>, 1> sinks{
			std::make_shared<crawlspace::server::isocline_sink_mt>()
	};

	const crawlspace::logger_config settings{
			.sinks = sinks,
			.pattern = "\\[%Y-%m-%d %H:%M:%S.%e] \\[%n] \\[%l] \\[%@] %!(): %v"
	};

	boost::asio::io_context io_context{};

	crawlspace::server::server_state state{};

	state.database = std::make_unique<crawlspace::server::database>(
			"crawlspace.db",
			state,
			io_context,
			settings);

	crawlspace::server::server server(
			io_context,
			2424,
			state,
			settings);

	server.listen();

	crawlspace::server::console console(io_context, server, state, settings);
	console.start();

	io_context.run();
}
