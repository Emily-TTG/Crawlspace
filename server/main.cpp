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

	boost::asio::io_context io_context{};

	crawlspace::server::server_state state{};

	state.config = {
			.sinks = sinks,
			.pattern = R"(\[%Y-%m-%d %H:%M:%S.%e] \[%n] \[%l] \[%@] %!(): %v)"
	};

	state.database = std::make_unique<crawlspace::server::database>(
			io_context,
			state,
			"crawlspace.db");

	crawlspace::server::server server(io_context, state, 2424);

	server.listen();

	crawlspace::server::console console(io_context, state, server);
	console.start();

	io_context.run();
}
