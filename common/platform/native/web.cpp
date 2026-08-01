#include <crawlspace/net/web.hpp>

#include <crawlspace/net/transport.hpp>

#include <boost/asio/redirect_error.hpp>
#include <boost/asio/use_awaitable.hpp>

#include <boost/beast/http.hpp>

namespace crawlspace {
	native_web_connection::native_web_connection(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::thread_pool& io_pool) :
			logger(logger),
			stream(io_pool),
			strand(io_pool.get_executor()) {}

	native_web_connection::~native_web_connection() = default;

	native_web_connection::native_web_connection(
			web_connection&&) noexcept = default;

	boost::asio::awaitable<boost::system::error_code>
			native_web_connection::connect(
			const boost::urls::url_view url) {

		if(url.scheme_id() != boost::urls::scheme::http &&
				url.scheme_id() != boost::urls::scheme::https) {

			co_return boost::system::errc::make_error_code(
					boost::system::errc::no_protocol_option);
		}

		origin = url;

		boost::asio::ip::tcp::resolver resolver(stream.get_executor());

		const auto result = co_await net::resolve_url(
				resolver,
				url,
				url.scheme_id() == boost::urls::scheme::http ? 80 : 443,
				logger);

		if(!result) co_return result.assume_error();

		boost::system::error_code error{};
		co_await stream.async_connect(
				result.assume_value(),
				boost::asio::redirect_error(
						boost::asio::use_awaitable,
						error));

		if(error) co_return error;

		co_return boost::system::error_code{};
	}

	boost::asio::awaitable<boost::system::error_code>
			native_web_connection::get(
			const boost::urls::url_view path) {

		const auto result = boost::urls::parse_origin_form(path);
		if(!result) co_return result.error();

		boost::beast::http::request<boost::beast::http::string_body> request{
				boost::beast::http::verb::get,
				result.unsafe_value(),
				11
		};

		request.set(boost::beast::http::field::host, origin.host_address());
		request.set(
				boost::beast::http::field::user_agent,
				"crawlspace/asset-fetch");

		co_await boost::beast::http::async_write(stream, request);

		co_return boost::system::error_code{};
	}
}
