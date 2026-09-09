#include <crawlspace/common/net.hpp>
#include <crawlspace/common/state.hpp>

namespace crawlspace {
	boost::urls::url normalize_connection_key(
			// ReSharper disable once CppPassValueParameterByConstReference
			const boost::urls::url_view base) {

		boost::urls::url key{};

		key.set_scheme_id(base.scheme_id());
		key.set_encoded_host(base.encoded_host());
		key.set_port_number(
				base.has_port() ?
				base.port_number() :
				boost::urls::default_port(base.scheme_id()));

		key.normalize();

		return key;
	}
}
