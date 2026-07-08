#pragma once

namespace crawlspace {
	using sinks = std::span<std::shared_ptr<spdlog::sinks::sink>>;

	struct logger_config {
		sinks sinks;
		std::string_view pattern;
	};

	void apply_logger_defaults(
			const std::shared_ptr<spdlog::logger>&,
			const logger_config&);
}
