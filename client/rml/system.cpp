#include <crawlspace/client/rml/system.hpp>

// NOTE(Emily): Large parts of the implementation are borrowed from
//              `rmlui/Backends/RmlUi_Platform_SDL.cpp`

namespace crawlspace::client::rml {
	system_interface::system_interface(
			const std::shared_ptr<spdlog::logger>& logger) :
			logger(logger) {}

	system_interface::~system_interface() = default;

	double system_interface::GetElapsedTime() {
		static const auto start = std::chrono::steady_clock::now();

		const auto elapsed = std::chrono::duration_cast<
				std::chrono::microseconds>(
				std::chrono::steady_clock::now() - start);

		// TODO(Emily): Probably some more elegant way to a) report this via.
		//              the native tick length of the clock and b) divide by
		//              the second duration rather than an arbitrary divisor.
		return static_cast<double>(elapsed.count()) / 1'000'000.0;
	}

	// TODO(Emily): Allow pushing the current document context for more
	//              descriptive logging.
	bool system_interface::LogMessage(
			const Rml::Log::Type type,
			const Rml::String& message) {

		spdlog::level::level_enum level{};
		switch(type) {
			case Rml::Log::LT_DEBUG: level = spdlog::level::debug; break;
			default: [[fallthrough]];
			case Rml::Log::LT_INFO: level = spdlog::level::info; break;
			case Rml::Log::LT_WARNING: level = spdlog::level::warn; break;
			case Rml::Log::LT_ERROR: level = spdlog::level::err; break;
			case Rml::Log::LT_ASSERT: level = spdlog::level::critical; break;
		}

		logger->log(
				spdlog::source_loc{
						std::source_location::current().file_name(),
						std::source_location::current().line(),
						"rml"
				},
				level,
				"{}",
				message);

		return true;
	}
}
