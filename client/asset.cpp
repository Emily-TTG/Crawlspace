#include <crawlspace/client/asset.hpp>

namespace crawlspace::client {
	client_asset_registry::client_asset_registry(
			const std::shared_ptr<spdlog::logger>& logger) :
			asset_registry(logger) {}

	client_asset_registry::~client_asset_registry() = default;
}
