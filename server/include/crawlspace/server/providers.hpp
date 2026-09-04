#pragma once

#include <boost/url/url.hpp>

namespace crawlspace::server {
	class world_location_provider {
	public:
		virtual ~world_location_provider();

	public:
		virtual boost::outcome_v2::result<std::optional<boost::urls::url>>
				world_location(boost::urls::url_view) = 0;

		virtual boost::outcome_v2::result<void> post_location(
				boost::urls::url_view) = 0;
	};
}
