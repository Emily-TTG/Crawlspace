#pragma once

#include <crawlspace/common/asset.hpp>

namespace crawlspace::client {
	class client_asset_registry : public asset_registry {
	public:
		// ReSharper disable once CppNonExplicitConvertingConstructor
		client_asset_registry(const std::shared_ptr<spdlog::logger>&);
		~client_asset_registry() override;
	};
}
