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

	template<typename value>
	using concurrent_flat_url_map = boost::unordered::pmr::concurrent_flat_map<
			boost::urls::url,
			value,
			url_hash,
			url_equal>;
}
