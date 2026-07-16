#pragma once

#include <crawlspace/common/async.hpp>

#include <boost/asio/awaitable.hpp>

#include <boost/beast/core/tcp_stream.hpp>

#include <boost/url/url.hpp>

namespace boost::asio {
	class thread_pool;
}

namespace crawlspace {
	// TODO(Emily): Build the optional proxy into this layer so we can never
	//              accidentally do a fetch not through the proxy.
	class native_web_connection {
	private:
		boost::beast::tcp_stream stream;
		boost::urls::url origin;

		strand_type strand;

	public:
		explicit native_web_connection(boost::asio::thread_pool&);
		~native_web_connection();

		native_web_connection(native_web_connection&&) noexcept;
		native_web_connection& operator=(
				native_web_connection&&) noexcept = delete;

		native_web_connection(const native_web_connection&) = delete;
		native_web_connection& operator=(
				const native_web_connection&) noexcept = delete;

	public:
		boost::asio::awaitable<boost::system::error_code> connect(
				const boost::urls::url&);

		boost::asio::awaitable<boost::system::error_code> get(
				const boost::urls::url&);

		// co_await boost::asio::dispatch(strand, boost::asio::use_awaitable);
		boost::asio::awaitable<boost::system::error_code> read(
				);
	};

	using web_connection = native_web_connection;
}
