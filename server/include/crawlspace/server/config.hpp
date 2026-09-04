#pragma once

#include <boost/url/url.hpp>

namespace crawlspace {
	struct config { // NOLINT(*-pro-type-member-init)
		bool allow_world_asset_from_local_peer;

		std::optional<boost::urls::url> proxy_base;
	};
}
