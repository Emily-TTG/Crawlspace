#pragma once

#include <boost/url/url.hpp>

namespace crawlspace {
	struct url_hash {
		using is_transparent = void;

		[[nodiscard]]
		std::size_t operator()(boost::urls::url_view) const noexcept;
	};

	struct url_equal {
		using is_transparent = void;

		[[nodiscard]]
		bool operator()(
				boost::urls::url_view,
				boost::urls::url_view) const noexcept;
	};
}
