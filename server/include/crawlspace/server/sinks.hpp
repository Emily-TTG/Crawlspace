#pragma once

#include <spdlog/sinks/base_sink.h>

namespace crawlspace::server {
	template<typename mutex>
	class isocline_sink final : public spdlog::sinks::base_sink<mutex> {
	protected:
		void sink_it_(const spdlog::details::log_msg&) override;
		void flush_() override;
	};
}
