#pragma once

#include <boost/url/url.hpp>

namespace crawlspace {
	struct server_config { // NOLINT(*-pro-type-member-init)
		std::optional<boost::urls::url> proxy_base;
	};
}
