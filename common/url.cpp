#include <crawlspace/common/url.hpp>

#include <boost/container_hash/hash.hpp>

namespace crawlspace {
	std::size_t url_hash::operator()(
		// ReSharper disable once CppPassValueParameterByConstReference
		const boost::urls::url_view key) const noexcept {

		const auto buffer = key.buffer();

		return boost::hash<std::string_view>{}(std::string_view(
				buffer.data(),
				buffer.size()));
	}

	bool url_equal::operator()(
			// ReSharper disable once CppPassValueParameterByConstReference
			const boost::urls::url_view a,
			// ReSharper disable once CppPassValueParameterByConstReference
			const boost::urls::url_view b) const noexcept {

		return a.buffer() == b.buffer();
	}
}
