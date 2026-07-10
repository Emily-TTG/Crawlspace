#include <crawlspace/client/client.hpp>

#include <boost/asio/connect.hpp>

namespace crawlspace::client {
	boost::outcome_v2::result<connect_result> connect(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::thread_pool& io_pool,
			const std::string_view address,
			const boost::asio::ip::port_type port) {

		boost::system::error_code error{};

		boost::asio::ip::tcp::resolver resolver(io_pool);
		const auto resolved = resolver.resolve(
				address,
				std::to_string(port),
				error);

		if(error) return error;

		boost::asio::ip::tcp::socket socket(io_pool);
		boost::asio::connect(socket, resolved, error);
		if(error) return error;

		return connect_result{
				net::reliable_transport(logger, std::move(socket)),
				net::unreliable_transport(logger, io_pool)
		};
	}
}
