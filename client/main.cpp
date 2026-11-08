#include <crawlspace/client/client.hpp>
#include <crawlspace/client/display.hpp>
#include <crawlspace/client/formatter.inl>
#include <crawlspace/client/sdl.hpp>

#include <crawlspace/common/allocator.hpp>
#include <crawlspace/common/async.inl>
#include <crawlspace/common/log.hpp>
#include <crawlspace/common/profile.hpp>
#include <crawlspace/common/sinks.inl>

#include <boost/asio/thread_pool.hpp>

#include <boost/uuid/uuid_io.hpp>

#include <spdlog/sinks/stdout_sinks.h>

#include <sodium.h>

// TODO(Emily): Need to review all the ReSharper/clang-tidy suppressions some
//              may be overly noisy.

int main() {
	using namespace crawlspace;

	const allocator_scope allocator_scope{};

	if(sodium_init() == -1) {
		throw std::runtime_error("failed to initialize libsodium");
	}

	profile::describe_program("crawlspace-client");

	std::array<std::shared_ptr<spdlog::sinks::sink>, 2> sinks{
			std::make_shared<spdlog::sinks::stdout_sink_mt>(),
			std::make_shared<profile_sink_mt>()
	};

	const logger_config settings{
			.sinks = sinks,
			.pattern = "[%Y-%m-%d %H:%M:%S.%e] [%n] [%l] [%@] %!(): %v"
	};

	const auto logger = std::make_shared<spdlog::logger>("client");
	apply_logger_defaults(logger, settings);

	// TODO(Emily): Under Emscripten we should try and keep down the thread
	//              count or even investigate keeping everything multiplexed
	//              depending on if profiles say it's viable even on mobile
	//              devices. Additional threads require workers that can bloat
	//              load times.
	boost::asio::thread_pool io_pool{};

	auto connect_future = coroutine::spawn_future(
			io_pool,
			client::connect(
					logger,
					io_pool,
					boost::urls::url("//localhost")));

	// TODO(Emily): In future we can now have more async work during
	//              resolve+connect.

	// TODO(Emily): Need to review a lot of `co_await` usages to ensure we're
	//              not over-eagerly awaiting where we could be letting
	//              operations async more cleanly before rejoining.

	client::create_sdl_environment(logger);

	client::display display(logger, "Crawlspace");

	SDL_DisplayMode* mode = nullptr;
	auto type = client::map_type::windowed;

	std::string enumerated = "\n";

	for(const auto& target : display.get_targets()) {
		enumerated += std::format(
				"{}{}:\n",
				target.name,
				target.primary ? " (primary)" : "");

		enumerated += std::format("\t- {}\n", *target.desktop_mode);

		for(const auto& fullscreen : target.fullscreen_modes) {
			enumerated += std::format("\t- {}\n", *fullscreen);
		}
	}

	enumerated.resize(enumerated.size() - 1);

	SPDLOG_LOGGER_INFO(
			logger,
			"{}",
			enumerated.empty() ? "<no display modes>" : enumerated);

	if(auto mapped = display.map_mode(mode, type); !mapped) {
		client::fatal_error(
				logger,
				std::format(
						"failed to create display: {}",
						mapped.assume_error()));
	}

	connect_future.wait();

	auto result = connect_future.get();
	if(!result) {
		client::fatal_error(
				logger,
				std::format(
						"failed to connect: {}",
						result.assume_error().message()));
	}

	const auto session = std::make_shared<client::client_session>(
			logger,
			io_pool,
			std::move(result.assume_value()));

	coroutine::spawn_detached(session->get_strand(), session->listen());

	coroutine::spawn_detached(
			io_pool,
			[&] -> awaitable {
				co_await session->authorize("user", "password");
				// co_await session->authorize_guest();
				co_await session->await_authorized();
				co_await session->send_message("Hello, world!");
				co_await session->join_world(
						"http://localhost:8000/world.json");
			});



	io_pool.join();

	client::destroy_sdl_environment();
}
