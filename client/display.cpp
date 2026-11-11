#include <crawlspace/client/display.hpp>
#include <crawlspace/client/sdl.hpp>

#include <OgreRoot.h>
#include <OgreRenderWindow.h>

#ifdef __APPLE__
# include <TargetConditionals.h>
#endif

namespace crawlspace::client {
	display::display(
			const std::shared_ptr<spdlog::logger>& logger,
			const std::string_view title) :
			logger(logger),
			title(title),
            base_mode{},
			selected_type{},
			window{} {

		update_targets();
	}

	display::~display() {
		cleanup_targets();

		if(window) SDL_DestroyWindow(window);
	}

	void display::cleanup_targets() const {
		for(const auto& target : targets) {
			SDL_free(target.fullscreen_modes.data());
		}
	}

	void display::update_targets() {
		cleanup_targets();

		const SDL_DisplayID primary_id = CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_GetPrimaryDisplay());

		int display_count = 0;
		SDL_DisplayID* displays = CRAWLSPACE_ERROR_LOG_SDL_NULL(
				logger,
				SDL_GetDisplays(&display_count));

		if(!displays) {
			SPDLOG_LOGGER_WARN(
					logger,
					"could not enumerate displays, fullscreen mode capability "
					"may be limited");
		}

		targets.reserve(display_count);
		for(int i = 0; i < display_count; ++i) {
			const SDL_DisplayID id = displays[i];
			const char* name = CRAWLSPACE_ERROR_LOG_SDL_NULL(
					logger,
					SDL_GetDisplayName(id));

			int fullscreen_count = 0;
			SDL_DisplayMode** fullscreen = CRAWLSPACE_ERROR_LOG_SDL_NULL(
					logger,
					SDL_GetFullscreenDisplayModes(
							id,
							&fullscreen_count));

			const SDL_DisplayMode* desktop = CRAWLSPACE_ERROR_LOG_SDL_NULL(
					logger,
					SDL_GetDesktopDisplayMode(id));

			const bool primary = id == primary_id;
			if(primary) base_mode = desktop;

			targets.emplace_back(display_target{
					.id = id,
					.primary = primary,
					.name = std::string(name ? name : "<unknown>"),
					.fullscreen_modes = {
							fullscreen,
							fullscreen + fullscreen_count
					},
					.desktop_mode = desktop
			});
		}

		SDL_free(displays);
	}

	glm::uvec2 display::base_windowed_size() const {
		return {
				base_mode ? base_mode->w / 2 : 1280,
				base_mode ? base_mode->h / 2 : 720
		};
	}

	std::span<const display_target> display::get_targets() {
		return targets;
	}

	glm::uvec2 display::get_dimension() const {
		const auto base = base_windowed_size();

		return {
				selected_mode ? selected_mode->w : base.x,
				selected_mode ? selected_mode->h : base.y
		};
	}

	boost::outcome_v2::result<void> display::map_mode(
			const SDL_DisplayMode* mode,
			const map_type type) {

		if(window) {
			// TODO(Emily): Re-mapping can't use properties so we need to
			//              branch on everything for the explicit setter
			//              functions over an existing window.
			SPDLOG_LOGGER_ERROR(
					logger,
					"display re-mapping is not yet supported");

			return application_error(application_error_code::not_implemented);
		}

		if(type == map_type::windowed && mode != nullptr) {
			SPDLOG_LOGGER_ERROR(
					logger,
					"display mode provided for windowed mapping");

			return application_error(application_error_code::bad_display_mode);
		}

		if(type != map_type::windowed && mode == nullptr) {
			SPDLOG_LOGGER_ERROR(
					logger,
					"no display mode provided");

			return application_error(application_error_code::bad_display_mode);
		}

		const auto base = base_windowed_size();

		const SDL_PropertiesID properties = CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_CreateProperties());

		if(!properties) {
			return application_error(
					application_error_code::external_library_error);
		}

		bool failed = !CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetBooleanProperty(
						properties,
						SDL_PROP_WINDOW_CREATE_BORDERLESS_BOOLEAN,
						type == map_type::fullscreen));

		failed = !CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetBooleanProperty(
						properties,
						SDL_PROP_WINDOW_CREATE_EXTERNAL_GRAPHICS_CONTEXT_BOOLEAN,
						true)) || failed;

		failed = !CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetBooleanProperty(
						properties,
						SDL_PROP_WINDOW_CREATE_FULLSCREEN_BOOLEAN,
						type != map_type::windowed)) || failed;

		failed = !CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetBooleanProperty(
						properties,
						SDL_PROP_WINDOW_CREATE_HIDDEN_BOOLEAN,
						type == map_type::exclusive)) || failed;

		// TODO(Emily): What's best practice for us here? How does UI handle
		//              HiDPI buffers.
		// SDL_PROP_WINDOW_CREATE_HIGH_PIXEL_DENSITY_BOOLEAN

		failed = !CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetBooleanProperty(
						properties,
						SDL_PROP_WINDOW_CREATE_MAXIMIZED_BOOLEAN,
						type == map_type::fullscreen)) || failed;

		failed = !CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetBooleanProperty(
						properties,
						SDL_PROP_WINDOW_CREATE_OPENGL_BOOLEAN,
						false)) || failed;

		failed = !CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetBooleanProperty(
						properties,
						SDL_PROP_WINDOW_CREATE_METAL_BOOLEAN,
						false)) || failed;

		failed = !CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetBooleanProperty(
						properties,
						SDL_PROP_WINDOW_CREATE_VULKAN_BOOLEAN,
						false)) || failed;

		failed = !CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetBooleanProperty(
						properties,
						SDL_PROP_WINDOW_CREATE_RESIZABLE_BOOLEAN,
						// TODO(Emily): Handle this -- requires notifying Ogre.
						/* type == map_type::windowed */ false)) || failed;

		failed = !CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetStringProperty(
						properties,
						SDL_PROP_WINDOW_CREATE_TITLE_STRING,
						title.c_str())) || failed;

		failed = !CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetNumberProperty(
						properties,
						SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER,
						mode ? mode->w : base.x)) || failed;

		failed = !CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetNumberProperty(
						properties,
						SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER,
						mode ? mode->h : base.y)) || failed;

		if(type == map_type::windowed) {
			failed = !CRAWLSPACE_ERROR_LOG_SDL_BOOL(
					logger,
					SDL_SetNumberProperty(
							properties,
							SDL_PROP_WINDOW_CREATE_X_NUMBER,
							SDL_WINDOWPOS_CENTERED)) || failed;

			failed = !CRAWLSPACE_ERROR_LOG_SDL_BOOL(
					logger,
					SDL_SetNumberProperty(
							properties,
							SDL_PROP_WINDOW_CREATE_Y_NUMBER,
							SDL_WINDOWPOS_CENTERED)) || failed;
		}

		if(failed) {
			SPDLOG_LOGGER_WARN(
					logger,
					"failed to set all desired properties, display "
					"may not appear correctly");
		}

		window = CRAWLSPACE_ERROR_LOG_SDL_NULL(
				logger,
				SDL_CreateWindowWithProperties(properties));

		if(!window) {
			return application_error(
					application_error_code::display_mapping_failed);
		}

		if(type != map_type::exclusive) {
			CRAWLSPACE_ERROR_LOG_SDL_BOOL(
					logger,
					SDL_SetWindowFullscreenMode(window, mode));
		}

		if(!CRAWLSPACE_ERROR_LOG_SDL_BOOL(logger, SDL_ShowWindow(window))) {
			return application_error(
					application_error_code::external_library_error);
		}

		selected_mode = mode ? mode : nullptr;
		selected_type = type;

		return boost::outcome_v2::success();
	}

	std::shared_ptr<Ogre::RenderWindow> display::attach(
			Ogre::Root& root) const {

		if(!window) {
			SPDLOG_LOGGER_ERROR(logger, "display is not initialized");
			return nullptr;
		}

		Ogre::NameValuePairList parameters{};

		const SDL_PropertiesID properties = CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_GetWindowProperties(window));

		// TODO(Emily): Unhandled platforms:
		//              - Android
		//              - iOS
		//              - macOS
		//              - Windows
		//              - Emscripten
		//              - Wayland
#ifdef __linux__
		const Sint64 xid = SDL_GetNumberProperty(
				properties,
				SDL_PROP_WINDOW_X11_WINDOW_NUMBER,
				-1);

		if(xid == -1) {
			SPDLOG_LOGGER_ERROR(logger, "failed to retrieve X11 window");
			return nullptr;
		}

		parameters["externalWindowHandle"] = std::to_string(xid);
#elif defined(TARGET_OS_OSX)
		const void* cocoa = SDL_GetPointerProperty(
				properties,
				SDL_PROP_WINDOW_COCOA_WINDOW_POINTER,
				nullptr);

		if(!cocoa) {
			SPDLOG_LOGGER_ERROR(logger, "failed to retrieve Cocoa window");
			return nullptr;
		}

		parameters["externalWindowHandle"] = std::to_string(
				reinterpret_cast<std::uintptr_t>(cocoa));
#else
# error "No window handoff adapter available"
#endif

	    // TODO(Emily): Possibly need to specialize for
	    //              `RenderWindow::getViewPointToPixelScale`?
		return std::shared_ptr<Ogre::RenderWindow>{
				root.createRenderWindow(
						"Crawlspace",
						get_dimension().x,
						get_dimension().y,
						selected_type == map_type::exclusive,
						&parameters),
				std::bind(
						static_cast<void(Ogre::Root::*)(Ogre::RenderTarget*)>(
								&Ogre::Root::destroyRenderTarget),
						&root,
						std::placeholders::_1)
		};
	}
}
