#include <crawlspace/client/client.hpp>

#include <crawlspace/common/async.hpp>
#include <crawlspace/common/protocol.hpp>
#include <crawlspace/common/log.hpp>

#include <boost/asio/io_context.hpp>

#include <boost/uuid/uuid_io.hpp>

#include <spdlog/sinks/stdout_sinks.h>

int main() {
	std::array<std::shared_ptr<spdlog::sinks::sink>, 1> sinks{
			std::make_shared<spdlog::sinks::stdout_sink_mt>()
	};

	const crawlspace::logger_config settings{
			.sinks = sinks,
			.pattern = "[%Y-%m-%d %H:%M:%S.%e] [%n] [%l] [%@] %!(): %v"
	};

	const auto logger = std::make_shared<spdlog::logger>("client");
	crawlspace::apply_logger_defaults(logger, settings);

	boost::asio::io_context context{};

	auto result = crawlspace::client::connect(
			logger,
			context,
			"localhost",
			crawlspace::protocol::port);

	if(!result) {
		throw std::runtime_error(fmt::format(
				"failed to connect: {}",
				result.error().message()));
	}

	const auto session = std::make_shared<crawlspace::client::client_session>(
			logger,
			std::move(result.value()));

	crawlspace::coroutine::spawn_detached(context, session->listen());

	crawlspace::coroutine::spawn_detached(
			context,
			[&] -> crawlspace::awaitable {
				co_await session->authorize("user", "password");
				// co_await session->authorize_guest();
				co_await session->await_authorized();
				co_await session->send_message("Hello, world!");
			});

	context.run();
}
