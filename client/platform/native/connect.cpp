#include <crawlspace/client/client.hpp>

#include <boost/asio/connect.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/use_awaitable.hpp>

namespace crawlspace::client {
	// TODO(Emily): Long-term Ed25519 keypair for official server verification.
	boost::asio::awaitable<connect_result> connect(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::thread_pool& io_pool,
			boost::urls::url url) {

		boost::asio::ip::tcp::resolver resolver(io_pool);

		const auto resolve_result = co_await net::resolve_url(
				resolver,
				std::move(url),
				protocol::port,
				logger,
				net::resolve_flags::none);

		if(!resolve_result) co_return resolve_result.assume_error();

		boost::system::error_code error{};
		boost::asio::ip::tcp::socket socket(io_pool);

		co_await boost::asio::async_connect(
				socket,
				resolve_result.assume_value(),
				boost::asio::redirect_error(
						boost::asio::use_awaitable,
						error));

		if(error) co_return error;

		co_return transport_pair{
				net::reliable_transport(logger, io_pool, std::move(socket)),
				net::unreliable_transport(logger, io_pool)
		};
	}
}
