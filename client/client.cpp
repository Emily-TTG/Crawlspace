#include <crawlspace/client/client.hpp>

#include <crawlspace/common/session.inl>

#include <boost/asio.hpp>

#include <boost/asio/redirect_error.hpp>
#include <boost/asio/use_awaitable.hpp>

namespace crawlspace {
	template class session<client::client_session, net::transport>;
}

namespace crawlspace::client {
	boost::outcome_v2::result<net::transport> connect(
			boost::asio::io_context& context,
			const std::string_view address,
			const std::uint16_t port) {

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

		return net::transport(std::move(socket));
	}

	client_session::client_session(
			const std::shared_ptr<spdlog::logger>& logger,
			net::transport&& transport) :
			session(logger, std::move(transport)),
			datagram_socket(get_executor()) {

		notify_on_close = false;
	}

	awaitable client_session::send_datagram(
		// ReSharper disable once CppParameterMayBeConst
		std::unique_ptr<std::pmr::vector<std::byte>> buffer) {

		auto self = this->shared_from_this();

		boost::system::error_code error{};
		co_await datagram_socket.async_send_to(
				boost::asio::const_buffer(buffer->data(), buffer->size()),
				server_datagram_endpoint,
				boost::asio::redirect_error(
						boost::asio::use_awaitable,
						error));

		if(error) SPDLOG_LOGGER_ERROR(logger, error.message());
	}

	awaitable client_session::start() {
		auto self = this->shared_from_this();

		const auto remote = transport.get_remote_endpoint();
		server_datagram_endpoint = boost::asio::ip::udp::endpoint(
				remote.address(),
				remote.port());

		datagram_socket.open(boost::asio::ip::udp::v4());
		datagram_socket.bind(boost::asio::ip::udp::endpoint(
				boost::asio::ip::udp::v4(),
				0));

		datagram_active = true;

		coroutine::spawn_detached(strand, listen_datagram());

		/*
		 * Client needs to initiate so the server can get an endpoint to return
		 * to.
		 */
		co_await send_datagram<protocol::null>({});
	}

	awaitable client_session::listen_datagram() {
		auto self = this->shared_from_this();

		while(datagram_active) {
			boost::system::error_code error{};

			const std::size_t bytes_received =
					co_await datagram_socket.async_receive_from(
							boost::asio::buffer(datagram_receive_buffer),
							sender_datagram_endpoint,
							boost::asio::redirect_error(
									boost::asio::use_awaitable,
									error));

			if(error == boost::asio::error::operation_aborted) co_return;

			if(!error &&
					bytes_received > 0 &&
					sender_datagram_endpoint == server_datagram_endpoint) {

				consume_datagram(std::span(
						datagram_receive_buffer.data(),
						bytes_received));
			}
		}
	}

	awaitable client_session::authorize(
			const std::string_view username,
			const std::string_view password) {

		co_await coroutine::spawn_awaitable(
				transport.get_executor(),
				[&]() -> awaitable {
					co_await begin_secure();
					co_await send<
							protocol::authorize, true, true>(
							{
									protocol::to_network_username(username),
									{
											static_cast<
													protocol::freeform_extent>(
													password.size())
									}
							},
							std::span(password));
				});

		co_return;
	}

	awaitable client_session::close() {
		auto self = this->shared_from_this();

		datagram_active = false;

		boost::system::error_code error{};
		datagram_socket.cancel(error);

		co_await session::close();
	}

	awaitable client_session::handle(
			const protocol::authorize_response& response) {

		uuid = protocol::from_network_uuid(response.uuid);

		SPDLOG_LOGGER_INFO(
				logger,
				"got authorized as '{}'",
				boost::uuids::to_string(uuid));

		co_await start();
	}

	awaitable client_session::handle(
			const protocol::authorize_failure& failure) {

		SPDLOG_LOGGER_INFO(
				logger,
				"authorization failed: {}",
				magic_enum::enum_name(failure.reason));

		co_return;
	}

	awaitable client_session::handle(
			const protocol::terminate&) {

		SPDLOG_LOGGER_INFO(logger, "server terminated connection");

		co_await close();
	}
}
