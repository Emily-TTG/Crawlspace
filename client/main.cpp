#include <crawlspace/client/client.hpp>

#include <crawlspace/common/async.inl>
#include <crawlspace/common/protocol.hpp>
#include <crawlspace/common/log.hpp>

#include <boost/asio/thread_pool.hpp>

#include <boost/uuid/uuid_io.hpp>

#include <spdlog/sinks/stdout_sinks.h>

#include <sodium.h>

int main() {
	if(sodium_init() == -1) {
		throw std::runtime_error("failed to initialize libsodium");
	}

	std::array<std::shared_ptr<spdlog::sinks::sink>, 1> sinks{
			std::make_shared<spdlog::sinks::stdout_sink_mt>()
	};

	const crawlspace::logger_config settings{
			.sinks = sinks,
			.pattern = "[%Y-%m-%d %H:%M:%S.%e] [%n] [%l] [%@] %!(): %v"
	};

	const auto logger = std::make_shared<spdlog::logger>("client");
	crawlspace::apply_logger_defaults(logger, settings);

	boost::asio::thread_pool io_pool{};

	auto connect_future = crawlspace::coroutine::spawn_future(
			io_pool,
			crawlspace::client::connect(
					logger,
					io_pool,
					std::move(boost::urls::url("localhost"))));

	// TODO(Emily): In future we can now have more async work during
	//              resolve+connect.

	connect_future.wait();

	auto result = connect_future.get();
	if(!result) {
		throw std::runtime_error(fmt::format(
				"failed to connect: {}",
				result.assume_error().message()));
	}

	const auto session = std::make_shared<crawlspace::client::client_session>(
			logger,
			io_pool,
			std::move(result.assume_value()));

	crawlspace::coroutine::spawn_detached(io_pool, session->listen());

	crawlspace::coroutine::spawn_detached(
			io_pool,
			[&] -> crawlspace::awaitable {
				co_await session->authorize("user", "password");
				// co_await session->authorize_guest();
				co_await session->await_authorized();
				co_await session->send_message("Hello, world!");
				co_await session->join_world("http://localhost/world.json");
			});

	io_pool.join();
}
