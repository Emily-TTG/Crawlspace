#pragma once

#include <SDL3/SDL_video.h>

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
		const SDL_DisplayMode* base_mode;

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

	public:
		[[nodiscard]]
		std::span<const display_target> get_targets();

		// Windowed display mode defaults to half the desktop display mode of
		// the target display.
		boost::outcome_v2::result<void> map_mode(
				const SDL_DisplayMode*,
				map_type);
	};
}

template<>
struct std::formatter<SDL_DisplayMode> {
	template<class context>
	// ReSharper disable once CppMemberFunctionMayBeStatic
	constexpr context::iterator parse(context& ctx) {
		return ctx.begin();
	}

	template<class context>
	// ReSharper disable once CppMemberFunctionMayBeStatic
	context::iterator format(
			const SDL_DisplayMode& mode,
			context& ctx) const {

		std::ostringstream out{};
		out << mode.w << 'x' << mode.h;
		out << '@' << mode.refresh_rate << ' ';
		out << magic_enum::enum_name(mode.format) << "bpp ";

		return std::ranges::copy(std::move(out).str(), ctx.out()).out;
	}
};
