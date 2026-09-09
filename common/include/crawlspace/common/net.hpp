#pragma once

#include <boost/url/url.hpp>

namespace crawlspace {
	struct common_state;

	[[nodiscard]]
	boost::urls::url normalize_connection_key(boost::urls::url_view);
}
