#pragma once

#include <crawlspace/common/asset.hpp>

namespace crawlspace::client {
	class client_asset_registry : public asset_registry {
	public:
		client_asset_registry(
				const std::shared_ptr<spdlog::logger>&,
				const std::shared_ptr<entt::registry>& scene);

		~client_asset_registry() override;

	public:
		handler_result get_handler(
				boost::urls::url_view,
				const abnf2spirit::mime::parsed&) override;
	};
}
