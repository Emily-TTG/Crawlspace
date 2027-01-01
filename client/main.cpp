#include <crawlspace/client/asset.hpp>
#include <crawlspace/client/client.hpp>
#include <crawlspace/client/display.hpp>
#include <crawlspace/client/event.inl>
#include <crawlspace/client/formatter.inl>
#include <crawlspace/client/ogre.hpp>
#include <crawlspace/client/sdl.hpp>
#include <crawlspace/client/state.hpp>

#include <crawlspace/client/rml/render.hpp>

#include <crawlspace/common/async.inl>
#include <crawlspace/common/error.hpp>
#include <crawlspace/common/filesystem.hpp>
#include <crawlspace/common/formatter.inl>
#include <crawlspace/common/log.hpp>
#include <crawlspace/common/world.hpp>

#include <boost/asio/thread_pool.hpp>

#include <boost/uuid/uuid_io.hpp>

#include <spdlog/sinks/stdout_sinks.h>

#include <sodium.h>

#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL_main.h>

#include <OgreRoot.h>
#include <OgreLogManager.h>
#include <OgreRenderWindow.h>
#include <OgreViewport.h>
#include <OgreGLPlugin.h>

#include <RmlUi/Core.h>
#include <RmlUi/Debugger/Debugger.h>

// TODO(Emily): Need to review all the ReSharper/clang-tidy suppressions some
//              may be overly noisy.

SDL_AppResult SDL_AppInit(void** appstate, int, char**) {
	using namespace crawlspace;

	std::array<std::shared_ptr<spdlog::sinks::sink>, 1> sinks{
			std::make_shared<spdlog::sinks::stdout_sink_mt>(),
	};

	const logger_config settings{
			.sinks = sinks,
			.pattern = "[%Y-%m-%d %H:%M:%S.%e] [%n] [%l] [%@] %!: %v"
	};

	const auto logger = std::make_shared<spdlog::logger>("client");
	apply_logger_defaults(logger, settings);

	if(!client::create_sdl_environment(logger)) return SDL_APP_FAILURE;

	auto& state = *new client::client_state{
			.common = {
					.config = {
							.allow_world_asset_from_local_peer = true,
					},
					.generic_pool = tbb::task_arena(1),
					.asset_pool = tbb::task_arena(4),
					.uuid_generator = {},
					.web_connections = {}
			},

			.config = {
					.register_filesystem_data_source =
							std::filesystem::canonical(".")
			},

			.logger = logger,

			.window = { logger, "Crawlspace" },

			.log_listener = { logger },
			.log_manager = {},
			.gl_plugin = {},
			.ogre = {},
			.scene_manager = {},
			.render_window = {},

			.render_interface = {},
			.system_interface = {},
			.rml = {},

			.event_context = {},
			.event_dispatch = { logger },

			.io_pool = {},

			.local_data = {},
			.local_world = {}
	};

	// TODO(Emily): Should ensure the default SDL title storage is ready
	//              ahead of filesystem operations.
	// TODO(Emily): Move out to common state init once we have config loading.
	if(const auto& path = state.config.register_filesystem_data_source) {
		if(auto result = llfio_v2::path(path.value()); !result) {
			SPDLOG_LOGGER_ERROR(
					logger,
					"failed to register filesystem data filter: {}",
					result.assume_error());
		}
		else {
			state.local_data.register_filter(
					std::make_unique<filesystem_filter>(
							logger,
							state.io_pool.get_executor(),
							std::move(result.assume_value())));
		}
	}

	auto scene = std::make_shared<entt::registry>();
	state.local_world = std::make_shared<world>(
			logger,
			state.io_pool,
			state.common.asset_pool,
			state.local_data,
			std::move(scene),
			std::make_unique<client::client_asset_registry>(logger, scene));

	auto world_load = coroutine::spawn_future(
			state.io_pool,
			[&] -> awaitable_error {
				co_return co_await state.local_world->load(
						boost::urls::url("file:///world.json"));
			});

	state.log_manager.createLog("ogre", true, false, true)->addListener(
			&state.log_listener);

	state.ogre = std::make_unique<Ogre::Root>("", "", "");
	state.scene_manager = std::shared_ptr<Ogre::SceneManager>(
			state.ogre->createSceneManager(),
			std::bind_front<&Ogre::Root::destroySceneManager>(
					state.ogre.get()));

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

	for(const auto& target : state.window.get_targets()) {
		enumerated += std::format(
				"{}{}:\n",
				target.name,
				target.primary ? " (primary)" : "");

		enumerated += std::format("\t- {} (desktop)\n", *target.desktop_mode);

		for(const auto& fullscreen : target.fullscreen_modes) {
			enumerated += std::format("\t- {}\n", *fullscreen);
		}
	}

	enumerated.resize(enumerated.size() - 1);

	SPDLOG_LOGGER_INFO(
			logger,
			"available display devices: {}",
			enumerated.empty() ? "<no display modes>" : enumerated);

	if(auto mapped = state.window.map_mode(mode, type); !mapped) {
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
	state.render_window = state.window.attach(*state.ogre);
	if(!state.render_window) {
		client::telegraph_error(
				logger,
				"failed to attach render backend to display");

		return SDL_APP_FAILURE;
	}

	Ogre::Camera* camera = state.scene_manager->createCamera("rmlui/camera");
	Ogre::Viewport* viewport = state.render_window->addViewport(camera);
	viewport->setBackgroundColour(Ogre::ColourValue{ 1, 0, 1, 1 });
	viewport->setClearEveryFrame(true);

	state.system_interface = std::make_unique<client::rml::system_interface>(
			logger);

	Rml::SetSystemInterface(state.system_interface.get());
	// TODO(Emily): Need to redirect Rml logs.
	if(!Rml::Initialise()) {
		client::telegraph_error(logger, "failed to initialize RmlUI");
		return SDL_APP_FAILURE;
	}

	state.render_interface = std::make_unique<client::rml::render_interface>(
			logger,
			state);

	state.scene_manager->addRenderQueueListener(state.render_interface.get());

	Rml::SetRenderInterface(state.render_interface.get());
	Rml::Debugger::SetVisible(true);

	state.rml = Rml::CreateContext(
			"Crawlspace",
			std::bit_cast<Rml::Vector2i>(state.window.get_dimension()),
			state.render_interface.get(),
			nullptr /* TODO(Emily): `TextInputHandler`. */);

	const auto document = state.rml->LoadDocumentFromMemory(
R"(
<rml>
	<head>
		<style>
		#test
		{
			display: block;

			background-color: #FF0000;
			border: 4px #00FF00;

			width: 300px;
			height: 300px;
		}
		</style>
	</head>

	<body>
		<div id="test"></div>
	</body>
</rml>
)");
	document->Show();
	state.render_interface->set_document(document);

	if(const auto world_result = world_load.get()) {
		SPDLOG_LOGGER_ERROR(
				logger,
				"failed to load local world: {}",
				world_result);

		return SDL_APP_FAILURE;
	}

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

	auto& state = *static_cast<client::client_state*>(appstate);

	// Need to kick the `io_context` awake since it's not handling any
	// "real" event traffic.
	if(state.event_context.stopped()) state.event_context.restart();

	// TODO(Emily): Completely arbitrary -- should probably the remainder of
	//              the framerate after graphics dispatch, minus a bit of
	//              buffer for SDL's own machinery; but convention
	//              (and latency) generally suggests we pump-then-render not
	//              the inverse.
	//              Should we just drain by `while(run_one())`?
	//              `SDL_HINT_MAIN_CALLBACK_RATE` also gives us a capping
	//              mechanism.
	state.event_context.run_for(4ms);

	// TODO(Emily): This probably needs a distinct sync rate from the input
	//              polling to match the display's selected mode.
	state.ogre->getRenderSystem()->_setRenderTarget(state.render_window.get());
	state.ogre->renderOneFrame();

	return state.event_dispatch.should_close() ? SDL_APP_SUCCESS : SDL_APP_CONTINUE;
}

// ReSharper disable once CppParameterMayBeConstPtrOrRef
SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* event) {
	using namespace crawlspace;

	auto& state = *static_cast<client::client_state*>(appstate);

	coroutine::spawn_detached(
			state.event_context,
			state.event_dispatch.handle(*event));

	return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void* appstate, SDL_AppResult) {
	using namespace crawlspace;

	Rml::Shutdown();

	auto& state = *static_cast<client::client_state*>(appstate);

	state.io_pool.join();

	state.render_interface.reset();

	delete &state;
}
