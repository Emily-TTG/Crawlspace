#include <crawlspace/net/web.hpp>

#include <crawlspace/net/transport.hpp>

#include <crawlspace/common/async.inl>
#include <crawlspace/common/error.hpp>
#include <crawlspace/common/formatter.inl>
#include <crawlspace/common/net.hpp>

#include <boost/asio/as_tuple.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/use_awaitable.hpp>

#include <boost/beast/http.hpp>
#include <boost/beast/http/message.hpp>

namespace crawlspace {
	native_web_connection::native_web_connection(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::thread_pool& io_pool) :
			logger(logger),
			fiber_name(profile::unique_fiber_name("web")),
			strand(make_strand(
					io_pool,
					fiber_name.c_str(),
					profile::group::web)),
			stream(strand),
			connect_block(
					strand,
					std::chrono::steady_clock::time_point::max()),
			connect_result(std::nullopt) {}

	native_web_connection::~native_web_connection() = default;

	native_web_connection::native_web_connection(
			web_connection&&) noexcept = default;

	// TODO(Emily): Switch to using a connection future rather than a blocking
	//              condition.
	boost::asio::awaitable<boost::system::error_code>
			native_web_connection::block_until_connect() {

		while(!connect_result) {
			co_await connect_block.async_wait(
					boost::asio::as_tuple(boost::asio::use_awaitable));

			if((co_await boost::asio::this_coro::cancellation_state).cancelled()
					!= boost::asio::cancellation_type::none) {

				co_return boost::asio::error::operation_aborted;
			}
		}

		co_return *connect_result;
	}

	boost::asio::awaitable<boost::system::error_code>
			native_web_connection::connect(
			const boost::urls::url_view url,
			const bool allow_local_peer) {

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"web::connect",
				profile::color::web);

		CRAWLSPACE_PROFILE_ZONE_TEXT(url.buffer().data(), url.buffer().size());
		profile::counters::web_connections.add();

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
				logger,
				net::resolve_flags::filter_endpoints |
				(allow_local_peer ?
						net::resolve_flags::allow_local_peer :
						net::resolve_flags::none));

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

	void native_web_connection::dispatch_connect(
			boost::urls::url&& url,
			bool allow_local_peer) {

		coroutine::spawn_detached(
				strand,
				[allow_local_peer](
						auto self,
						boost::urls::url target) -> awaitable {

					self->connect_result = co_await self->connect(
							target,
							allow_local_peer);

					self->connect_block.cancel();
				}(shared_from_this(), std::move(url)));
	}

	boost::asio::awaitable<boost::system::error_code>
			native_web_connection::await_connect() {

		co_return co_await coroutine::spawn_awaitable(
				strand,
				block_until_connect());
	}

	boost::asio::awaitable<native_web_connection::get_result>
			native_web_connection::get(
			const boost::urls::url path,
			fu2::unique_function<chunk_handler> handle_chunk) {

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"web::get",
				profile::color::web);

		CRAWLSPACE_PROFILE_ZONE_TEXT(
				path.buffer().data(),
				path.buffer().size());

		if(path.has_scheme() || path.has_authority()) {
			if(!path.has_scheme() ||
					normalize_connection_key(path) != origin) {

				co_return application_error(
						application_error_code::url_origin_mismatch);
			}
		}

		std::string target(path.encoded_target());
		if(!target.starts_with('/')) target = "/" + target;

		boost::beast::http::request<boost::beast::http::string_body> request{
				boost::beast::http::verb::get,
				target,
				11
		};

		request.set(
				boost::beast::http::field::host,
				origin.encoded_host_and_port());

		request.set(
				boost::beast::http::field::user_agent,
				"crawlspace/asset-fetch");

		// TODO(Emily): Designing for HTTP/2 multiplexing, only processing at
		//              head of line here.
		request.keep_alive(true);

		boost::system::error_code error{};
		// The write sizes here should all be relatively short. If we want to
		// allow larger HTTP requests we should allow the write to be
		// completion-driven.
		co_await boost::beast::http::async_write(
				stream,
				request,
				boost::asio::redirect_error(
						boost::asio::use_awaitable,
						error));

		if(error) co_return error;

		// TODO(Emily): How does `async_read_some`/`async_read_header` behave?
		// TODO(Emily): HTTP/1.1 pipelining would be nice here.
		co_return coroutine::spawn_future(
				strand,
				[&] -> boost::asio::awaitable<boost::system::error_code> {
					boost::beast::http::response<
							boost::beast::http::buffer_body> response{};

					std::size_t _{};
					std::tie(error, _) = co_await boost::beast::http::async_read(
							stream,
							buffer,
							response,
							boost::asio::as_tuple(boost::asio::deferred));

					if(error) co_return error;

					// TODO(Emily): Doesn't handle chunked response.
					const auto body = response.body();
					const auto data = static_cast<const std::byte*>(body.data);

					const auto content_type = response.base().at(
							boost::beast::http::field::content_type);

					const auto mime = abnf2spirit::mime::parse(content_type);
					if(!mime) {
						SPDLOG_LOGGER_ERROR(
								logger,
								"failed to parse 'Content-Type: {}' for request '{}'",
								content_type,
								// TODO(Emily): This could be dead by the time we get here.
								path);

						co_return application_error(application_error_code::malformed_content_type);
					}

					co_await handle_chunk(
							std::span(data, data + body.size),
							true,
							mime.value());

					co_return application_error(application_error_code::success);
				});
	}
}
