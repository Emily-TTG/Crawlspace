#include <crawlspace/client/client.hpp>
#include <crawlspace/client/display.hpp>
#include <crawlspace/client/event.inl>
#include <crawlspace/client/formatter.inl>
#include <crawlspace/client/ogre.hpp>
#include <crawlspace/client/sdl.hpp>

#include <crawlspace/common/async.inl>
#include <crawlspace/common/log.hpp>

#include <boost/asio/thread_pool.hpp>

#include <boost/uuid/uuid_io.hpp>

#include <spdlog/sinks/stdout_sinks.h>

#include <sodium.h>

#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL_main.h>

#include <OgreRoot.h>
#include <OgreLogManager.h>
#include <OgreGLPlugin.h>

namespace crawlspace::client {
	struct app_state {
		std::shared_ptr<spdlog::logger> logger;

		display display;

		log_listener log_listener;
		Ogre::LogManager log_manager;
		Ogre::GLPlugin gl_plugin;
		std::shared_ptr<Ogre::Root> ogre;
		// TODO(Emily): Ensure order of destruction.
		std::shared_ptr<Ogre::RenderWindow> render_window;

		boost::asio::io_context event_dispatch;
		dispatch dispatch;

		boost::asio::thread_pool io_pool;
	};
}

// TODO(Emily): Need to review all the ReSharper/clang-tidy suppressions some
//              may be overly noisy.

SDL_AppResult SDL_AppInit(void** appstate, int, char**) {
	using namespace crawlspace;

	std::array<std::shared_ptr<spdlog::sinks::sink>, 1> sinks{
			std::make_shared<spdlog::sinks::stdout_sink_mt>(),
	};

	const logger_config settings{
			.sinks = sinks,
			.pattern = "[%Y-%m-%d %H:%M:%S.%e] [%n] [%l] [%@] %!(): %v"
	};

	const auto logger = std::make_shared<spdlog::logger>("client");
	apply_logger_defaults(logger, settings);

	if(!client::create_sdl_environment(logger)) return SDL_APP_FAILURE;

	client::app_state& state = *new client::app_state{
			.logger = logger,

			.display = { logger, "Crawlspace" },

			.log_listener = client::log_listener(logger),
			.log_manager = {},
			.gl_plugin = {},
			.ogre = {},
			.render_window = {},

			.event_dispatch = {},
			.dispatch = client::dispatch(logger),

			.io_pool = {}
	};

	state.log_manager.createLog("ogre", true, false, true)->addListener(
			&state.log_listener);

	state.ogre = std::make_shared<Ogre::Root>("", "", "");
	state.gl_plugin.install();

	*appstate = &state;

	if(sodium_init() == -1) {
		client::telegraph_error(logger, "failed to initialize libsodium");
		return SDL_APP_FAILURE;
	}

	// TODO(Emily): Under Emscripten we should try and keep down the thread
	//              count or even investigate keeping everything multiplexed
	//              depending on if profiles say it's viable even on mobile
	//              devices. Additional threads require workers that can bloat
	//              load times.

	// auto connect_future = coroutine::spawn_future(
	// 		state.io_pool,
	// 		client::connect(
	// 				logger,
	// 				state.io_pool,
	// 				boost::urls::url("//localhost")));

	// TODO(Emily): In future we can now have more async work during
	//              resolve+connect.

	// TODO(Emily): Need to review a lot of `co_await` usages to ensure we're
	//              not over-eagerly awaiting where we could be letting
	//              operations async more cleanly before rejoining.

	SDL_DisplayMode* mode = nullptr;
	auto type = client::map_type::windowed;

	std::string enumerated = "\n";

	for(const auto& target : state.display.get_targets()) {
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
			"available display devices: {}",
			enumerated.empty() ? "<no display modes>" : enumerated);

	if(auto mapped = state.display.map_mode(mode, type); !mapped) {
		client::telegraph_error(
				logger,
				std::format(
						"failed to create display: {}",
						mapped.assume_error()));

		return SDL_APP_FAILURE;
	}

	enumerated = "\n";

	bool set_renderer = false;
	for(const auto& renderer : state.ogre->getAvailableRenderers()) {
		enumerated += std::format("\t- {}", renderer->getName());

		if(!set_renderer) {
			set_renderer = true;
			state.ogre->setRenderSystem(renderer);
		}
	}

	SPDLOG_LOGGER_INFO(
			logger,
			"available render backends: {}",
			enumerated.empty() ? "<no render backends>" : enumerated);

	if(enumerated.empty()) {
		client::telegraph_error(logger, "no render backends were available");
		return SDL_APP_FAILURE;
	}

	state.ogre->initialise();
	state.render_window = state.display.attach(*state.ogre);

	// connect_future.wait();
	//
	// auto result = connect_future.get();
	// if(!result) {
	// 	client::telegraph_error(
	// 			logger,
	// 			std::format(
	// 					"failed to connect: {}",
	// 					result.assume_error().message()));
	//
	// 	return SDL_APP_FAILURE;
	// }

	// const auto session = std::make_shared<client::client_session>(
	// 		logger,
	// 		state.io_pool,
	// 		std::move(result.assume_value()));
	//
	// coroutine::spawn_detached(session->get_strand(), session->listen());
	//
	// coroutine::spawn_detached(
	// 		state.io_pool,
	// 		[&] -> awaitable {
	// 			co_await session->authorize("user", "password");
	// 			// co_await session->authorize_guest();
	// 			co_await session->await_authorized();
	// 			co_await session->send_message("Hello, world!");
	// 			co_await session->join_world(
	// 					"http://localhost:8000/world.json");
	// 		});

	return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void* appstate) {
	using namespace crawlspace;

	[[maybe_unused]] auto& state = *static_cast<client::app_state*>(appstate);

	// Need to kick the `io_context` awake since it's not handling any
	// "real" event traffic.
	if(state.event_dispatch.stopped()) state.event_dispatch.restart();

	// TODO(Emily): Completely arbitrary -- should probably the remainder of
	//              the framerate after graphics dispatch, minus a bit of
	//              buffer for SDL's own machinery; but convention
	//              (and latency) generally suggests we pump-then-render not
	//              the inverse.
	//              Should we just drain by `while(run_one())`?
	//              `SDL_HINT_MAIN_CALLBACK_RATE` also gives us a capping
	//              mechanism.
	state.event_dispatch.run_for(4ms);

	// TODO(Emily): This probably needs a distinct sync rate from the input
	//              polling to match the display's selected mode.
	state.ogre->renderOneFrame();

	return state.dispatch.should_close() ? SDL_APP_SUCCESS : SDL_APP_CONTINUE;
}

// ReSharper disable once CppParameterMayBeConstPtrOrRef
SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* event) {
	using namespace crawlspace;

	auto& state = *static_cast<client::app_state*>(appstate);

	coroutine::spawn_detached(
			state.event_dispatch,
			state.dispatch.handle(*event));

	return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void* appstate, SDL_AppResult) {
	using namespace crawlspace;

	auto& state = *static_cast<client::app_state*>(appstate);

	state.io_pool.join();

	delete &state;
}
