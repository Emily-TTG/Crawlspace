#pragma once

#include <boost/container_hash/hash.hpp>

#include <boost/url/url.hpp>

namespace crawlspace {
	struct url_hash {
		using is_transparent = void;

		[[nodiscard]]
		std::size_t operator()(const boost::urls::url_view&) const noexcept;
	};

	struct url_equal {
		using is_transparent = void;

		[[nodiscard]]
		bool operator()(
				const boost::urls::url_view&,
				const boost::urls::url_view&) const noexcept;
	};
}
