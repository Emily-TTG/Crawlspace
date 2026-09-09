#pragma once

#include <crawlspace/common/async.hpp>

#include <boost/asio/awaitable.hpp>

#include <boost/beast/core/flat_buffer.hpp>
#include <boost/beast/core/tcp_stream.hpp>

#include <boost/beast/http/buffer_body_fwd.hpp>
#include <boost/beast/http/message_fwd.hpp>

#include <boost/url/url.hpp>

#include <abnf2spirit/mime.hpp>

namespace boost::asio {
	class thread_pool;
}

namespace crawlspace {
	// TODO(Emily): Build the optional proxy into this layer so we can never
	//              accidentally do a fetch not through the proxy.
	class native_web_connection :
			public std::enable_shared_from_this<native_web_connection> {

		using response = const boost::beast::http::response<
				boost::beast::http::buffer_body>;

		using get_result = boost::outcome_v2::result<
				std::future<boost::system::error_code>>;

		using chunk_handler = awaitable(
				std::span<const std::byte>,
				bool,
				abnf2spirit::mime::parsed);

	private:
		std::shared_ptr<spdlog::logger> logger;

		std::string fiber_name;
		strand_type strand;

		boost::beast::tcp_stream stream;
		boost::urls::url origin;

		// TODO(Emily): Unbounded.
		boost::beast::flat_buffer buffer;

		boost::asio::steady_timer connect_block;
		std::optional<boost::system::error_code> connect_result;

	public:
		explicit native_web_connection(
				const std::shared_ptr<spdlog::logger>&,
				boost::asio::thread_pool&);

		~native_web_connection();

		native_web_connection(native_web_connection&&) noexcept;
		native_web_connection& operator=(
				native_web_connection&&) noexcept = delete;

		native_web_connection(const native_web_connection&) = delete;
		native_web_connection& operator=(
				const native_web_connection&) noexcept = delete;

	private:
		boost::asio::awaitable<boost::system::error_code>
				block_until_connect();

	public:
		boost::asio::awaitable<boost::system::error_code> connect(
				boost::urls::url_view,
				bool = false);

		void dispatch_connect(
				boost::urls::url&&,
				bool = false);

		boost::asio::awaitable<boost::system::error_code> await_connect();

		boost::asio::awaitable<get_result> get(
				boost::urls::url_view,
				fu2::unique_function<chunk_handler>);

		// co_await boost::asio::dispatch(strand, boost::asio::use_awaitable);
		// boost::asio::awaitable<boost::system::error_code> read();
	};

	using web_connection = native_web_connection;
}
