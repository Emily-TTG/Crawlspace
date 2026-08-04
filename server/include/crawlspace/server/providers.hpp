#pragma once

#include <boost/url/url.hpp>

namespace crawlspace::server {
	class web_proxy_provider {
	public:
		virtual ~web_proxy_provider();

	public:
		virtual boost::outcome_v2::result<boost::urls::url> proxy_url(
				boost::urls::url_view) = 0;
	};

	class world_location_provider {
	public:
		virtual ~world_location_provider();

	public:
		virtual boost::outcome_v2::result<std::optional<boost::urls::url>>
				world_location(boost::urls::url_view) = 0;
	};
}
