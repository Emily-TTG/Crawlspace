#include <crawlspace/client/ogre.hpp>

namespace crawlspace::client::ogre {
	log_listener::log_listener(const std::shared_ptr<spdlog::logger>& logger) :
			logger(logger),
			mask(true) {}

	log_listener::~log_listener() = default;

	log_listener::log_listener(const log_listener&) = default;
	log_listener& log_listener::operator=(
			const log_listener&) noexcept = default;

	log_listener::log_listener(log_listener&&) noexcept = default;
	log_listener& log_listener::operator=(log_listener&&) noexcept = default;

	void log_listener::set_masked(const bool value) {
		mask = value;
	}

	void log_listener::messageLogged(
				const Ogre::String& message,
				const Ogre::LogMessageLevel message_level,
				bool,
				const Ogre::String&,
				bool& skip) {

		skip = true;

		// ReSharper disable once CppInitializedValueIsAlwaysRewritten
		spdlog::level::level_enum level{};
		switch(message_level) {
			case Ogre::LML_TRIVIAL: level = spdlog::level::trace; break;
			default: [[fallthrough]];
			case Ogre::LML_NORMAL: level = spdlog::level::info; break;
			case Ogre::LML_WARNING: level = spdlog::level::warn; break;
			case Ogre::LML_CRITICAL: level = spdlog::level::critical; break;
		}

		if(level < spdlog::level::warn && mask) return;

		logger->log(
				spdlog::source_loc{
						std::source_location::current().file_name(),
						std::source_location::current().line(),
						"ogre"
				},
				level,
				"{}",
				message);
	}
}
