#pragma once

#include <crawlspace/common/profile.hpp>
#include <crawlspace/common/sinks.hpp>

namespace crawlspace {
	[[nodiscard]]
	constexpr std::uint32_t profile_color_of(
			const spdlog::level::level_enum level) {

		switch(level) {
			case spdlog::level::critical:
			case spdlog::level::err: return profile::color::error;
			case spdlog::level::warn: return 0xF39C12;
			case spdlog::level::debug:
			case spdlog::level::trace: return 0x7F8C8D;
			default: return 0xBDC3C7;
		}
	}

	template<typename mutex>
	void profile_sink<mutex>::sink_it_(
			const spdlog::details::log_msg& message) {

		if(!CRAWLSPACE_PROFILE_CONNECTED) return;

		const auto formatted = std::format(
				"[{}] {}",
				std::string_view(
						message.logger_name.data(),
						message.logger_name.size()),
				std::string_view(
						message.payload.data(),
						message.payload.size()));

		CRAWLSPACE_PROFILE_MESSAGE_COLORED(
				formatted.data(),
				formatted.size(),
				profile_color_of(message.level));
	}

	template<typename mutex>
	void profile_sink<mutex>::flush_() {}

	using profile_sink_mt = profile_sink<std::mutex>;
	using profile_sink_st = profile_sink<spdlog::details::null_mutex>;
}
