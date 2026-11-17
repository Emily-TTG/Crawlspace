#include <crawlspace/common/transport.hpp>

#include <boost/asio/detail/socket_option.hpp>

#include <sys/socket.h>

namespace crawlspace::net {
	std::size_t native_unreliable_transport::get_socket_concurrency(
			const std::size_t max) {

		return max;
	}

	boost::system::error_code native_unreliable_transport::set_reuse_port() {
		boost::system::error_code error{};

		if(socket.set_option(
				boost::asio::socket_base::reuse_address(true),
				error)) {

			return error;
		}

		auto option = boost::asio::detail::socket_option::boolean<
				SOL_SOCKET,
				CRAWLSPACE_REUSEPORT_OPTION>(true);

		if(socket.set_option(option, error)) {
			return error;
		}

		return {};
	}
}
