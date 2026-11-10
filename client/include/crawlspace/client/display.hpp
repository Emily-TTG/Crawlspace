#pragma once

#include <glm/vec2.hpp>

#include <SDL3/SDL_video.h>

namespace Ogre {
	class Root;
	class RenderWindow;
}

namespace crawlspace::client {
	struct display_target {
		SDL_DisplayID id;
		bool primary;

		std::string name;

		std::span<SDL_DisplayMode*> fullscreen_modes;
		const SDL_DisplayMode* desktop_mode;
	};

	enum class map_type {
		fullscreen,
		exclusive,
		windowed
	};

	class display {
	private:
		std::shared_ptr<spdlog::logger> logger;

		std::string title;

		std::vector<display_target> targets;
		std::optional<const SDL_DisplayMode&> base_mode;

		map_type selected_type;
		std::optional<const SDL_DisplayMode&> selected_mode;

		SDL_Window* window;

	public:
		display(const std::shared_ptr<spdlog::logger>&, std::string_view);
		~display();

	public:
		display(const display&) = delete;
		display& operator=(const display&) noexcept = delete;

		display(display&&) noexcept = delete;
		display& operator=(display&&) noexcept = delete;

	private:
		void cleanup_targets() const;
		void update_targets();

		[[nodiscard]]
		glm::uvec2 base_windowed_size() const;

	public:
		[[nodiscard]]
		std::span<const display_target> get_targets();

		[[nodiscard]]
		glm::uvec2 get_dimension() const;

		// Windowed display mode defaults to half the desktop display mode of
		// the target display.
		[[nodiscard]]
		boost::outcome_v2::result<void> map_mode(
				const SDL_DisplayMode*,
				map_type);

		[[nodiscard]]
		std::shared_ptr<Ogre::RenderWindow> attach(Ogre::Root&) const;
	};
}
