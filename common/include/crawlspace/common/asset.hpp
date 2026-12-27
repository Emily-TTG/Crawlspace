#pragma once

#include <crawlspace/common/data.hpp>

namespace abnf2spirit::mime {
	struct parsed;
}

namespace crawlspace {
	class asset_registry {
	public:
		struct handler_info {
			fu2::unique_function<data_filter::stream_handler> handler;
			read_info info;
		};

		using handler_result = boost::outcome_v2::result<handler_info>;

	private:
		std::shared_ptr<spdlog::logger> logger;

	public:
		explicit asset_registry(const std::shared_ptr<spdlog::logger>&);
		virtual ~asset_registry();

	public:
		asset_registry(const asset_registry&) = delete;
		asset_registry& operator=(const asset_registry&) noexcept = delete;

		asset_registry(asset_registry&&) noexcept;
		asset_registry& operator=(asset_registry&&) noexcept;

	public:
		virtual handler_result get_handler(const abnf2spirit::mime::parsed&);
	};
}
