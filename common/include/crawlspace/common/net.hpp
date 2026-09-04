#pragma once

#include <boost/url/url.hpp>

namespace crawlspace {
	[[nodiscard]]
	boost::urls::url normalize_connection_key(boost::urls::url_view);
}
