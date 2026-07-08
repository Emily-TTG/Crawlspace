#include <crawlspace/common/log.hpp>

namespace crawlspace {
	void apply_logger_defaults(
			const std::shared_ptr<spdlog::logger>& logger,
			const logger_config& config) {

		auto& logger_sinks = logger->sinks();
		logger_sinks.insert(
				logger_sinks.end(),
				config.sinks.begin(),
				config.sinks.end());

		logger->set_pattern(std::string(config.pattern));
		logger->set_level(spdlog::level::trace);
	}
}
