#include <crawlspace/common/transport.hpp>

namespace crawlspace::net {
	std::size_t native_unreliable_transport::get_socket_concurrency(
			const std::size_t) {

		return 1;
	}

	// ReSharper disable once CppMemberFunctionMayBeStatic
	boost::system::error_code native_unreliable_transport::set_reuse_port() { // NOLINT(*-convert-member-functions-to-static)
		return {};
	}
}
