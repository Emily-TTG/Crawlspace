#pragma once

namespace crawlspace {
	using logger_sinks = std::span<std::shared_ptr<spdlog::sinks::sink>>;

	struct logger_config {
		logger_sinks sinks;
		std::string_view pattern;
	};

	void apply_logger_defaults(
			const std::shared_ptr<spdlog::logger>&,
			const logger_config&);
}
