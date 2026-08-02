#pragma once

#include <boost/url/url.hpp>

namespace crawlspace::server {
	class web_proxy_provider {
	public:
		virtual ~web_proxy_provider();

	public:
		virtual boost::urls::url proxy_url(boost::urls::url_view) = 0;
	};
}
