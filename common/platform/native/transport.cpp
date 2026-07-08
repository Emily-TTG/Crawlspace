#include <crawlspace/net/transport.hpp>

#include <boost/asio/read.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/asio/write.hpp>

namespace crawlspace::net {
	native_transport::native_transport(
			boost::asio::ip::tcp::socket&& socket) :
			socket(std::move(socket)) {}

	native_transport::~native_transport() = default;

	native_transport::native_transport(
			native_transport&&) noexcept = default;

	native_transport& native_transport::operator=(
			native_transport&&) noexcept = default;

	boost::asio::awaitable<boost::system::error_code> native_transport::read(
			boost::asio::streambuf& buffer,
			const decltype(boost::asio::transfer_exactly(0)) size) {

		boost::system::error_code error{};
		co_await boost::asio::async_read(
				socket,
				buffer,
				size,
				boost::asio::redirect_error(
						boost::asio::use_awaitable,
						error));

		co_return error;
	}

	boost::asio::awaitable<boost::system::error_code> native_transport::write(
			const boost::asio::const_buffer& buffer) {

		boost::system::error_code error{};
		co_await boost::asio::async_write(
				socket,
				buffer,
				boost::asio::redirect_error(
						boost::asio::use_awaitable,
						error));

		co_return error;
	}

	boost::system::error_code native_transport::close() {
		boost::system::error_code error{};
		socket.close(error);

		return error;
	}

	bool native_transport::alive() const {
		return socket.is_open();
	}

	boost::asio::any_io_executor native_transport::get_executor() {
		return socket.get_executor();
	}

	boost::asio::ip::tcp::endpoint
			native_transport::get_remote_endpoint() const {

		return socket.remote_endpoint();
	}
}
