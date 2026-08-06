#include <crawlspace/common/log.hpp>

namespace crawlspace {
	namespace {
		std::mutex logger_lock;
		std::vector<std::weak_ptr<spdlog::logger>> known_loggers;
		spdlog::level::level_enum global_level = spdlog::level::trace;

		void sweep_loggers() {
			std::erase_if(
					known_loggers,
					[](const auto& entry) { return entry.expired(); });
		}
	}

	void apply_logger_defaults(
			const std::shared_ptr<spdlog::logger>& logger,
			const logger_config& config) {

		auto& logger_sinks = logger->sinks();
		logger_sinks.insert(
				logger_sinks.end(),
				config.sinks.begin(),
				config.sinks.end());

		logger->set_pattern(std::string(config.pattern));

		const std::scoped_lock guard(logger_lock);

		sweep_loggers();
		known_loggers.emplace_back(logger);

		logger->set_level(global_level);
	}

	void set_global_log_level(const spdlog::level::level_enum level) {
		const std::scoped_lock guard(logger_lock);

		global_level = level;
		sweep_loggers();

		for(const auto& entry : known_loggers) {
			if(const auto logger = entry.lock()) logger->set_level(level);
		}
	}
}
