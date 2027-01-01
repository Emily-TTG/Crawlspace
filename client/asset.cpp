#include <crawlspace/client/asset.hpp>

namespace crawlspace::client {
	client_asset_registry::client_asset_registry(
			const std::shared_ptr<spdlog::logger>& logger,
			const std::shared_ptr<entt::registry>& scene) :
			asset_registry(logger, scene) {}

	client_asset_registry::~client_asset_registry() = default;

	asset_registry::handler_result client_asset_registry::get_handler(
			const boost::urls::url_view uri,
			const abnf2spirit::mime::parsed& mime) {

		return asset_registry::get_handler(uri, mime);
	}
}
