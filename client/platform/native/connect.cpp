#include <crawlspace/client/client.hpp>

#include <boost/asio/connect.hpp>

namespace crawlspace::client {
	boost::outcome_v2::result<connect_result> connect(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::io_context& context,
			const std::string_view address,
			const boost::asio::ip::port_type port) {

		boost::system::error_code error{};

		boost::asio::ip::tcp::resolver resolver(context);
		const auto resolved = resolver.resolve(
				address,
				std::to_string(port),
				error);

		if(error) return error;

		boost::asio::ip::tcp::socket socket(context);
		boost::asio::connect(socket, resolved, error);
		if(error) return error;

		return connect_result{
				net::reliable_transport(logger, std::move(socket)),
				net::unreliable_transport(logger, socket.get_executor())
		};
	}
}
