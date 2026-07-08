#pragma once

#include <crawlspace/server/sinks.hpp>

#include <isocline.h>

namespace crawlspace::server {
	template<typename mutex>
	void isocline_sink<mutex>::sink_it_(
			const spdlog::details::log_msg& message) {

		spdlog::memory_buf_t formatted;
		spdlog::sinks::base_sink<mutex>::formatter_->format(
				message,
				formatted);

		std::string_view view(formatted.data(), formatted.size());
		while(!view.empty() && (view.back() == '\n' || view.back() == '\r')) {
			view.remove_suffix(1);
		}

		ic_println(std::string(view).c_str());
	}

	template<typename mutex>
	void isocline_sink<mutex>::flush_() {}

	using isocline_sink_mt = isocline_sink<std::mutex>;
	using isocline_sink_st = isocline_sink<spdlog::details::null_mutex>;
}
