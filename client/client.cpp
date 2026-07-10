#include <crawlspace/client/client.hpp>

#include <crawlspace/common/session.inl>

#include <boost/asio/connect.hpp>

namespace crawlspace {
	template class session<client::client_session, net::reliable_transport>;
}

namespace crawlspace::client {
	boost::outcome_v2::result<connect_result> connect(
			const std::shared_ptr<spdlog::logger>& logger,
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

		return connect_result{
				net::reliable_transport(logger, std::move(socket)),
				net::unreliable_transport(logger, socket.get_executor())
		};
	}

	client_session::client_session(
			const std::shared_ptr<spdlog::logger>& logger,
			connect_result&& connection) :
			session(
					logger,
					std::move(std::get<net::reliable_transport>(connection))),
			unreliable(std::move(
					std::get<net::unreliable_transport>(connection))){

		notify_on_close = false;
	}

	awaitable client_session::start() {
		auto self = this->shared_from_this();

		const auto endpoint = transport.get_remote_endpoint();

		if(const auto error = unreliable.bind(
				boost::asio::ip::address_v4::any(), 0)) {

			SPDLOG_LOGGER_ERROR(logger, error.message());
			co_return;
		}

		unreliable.set_default_remote(endpoint.address(), endpoint.port());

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
			const auto [ received, sender, error ] = co_await unreliable.read(
					std::span(unreliable_receive_buffer));

			if(error) {
				if(error == boost::asio::error::operation_aborted) co_return;

				SPDLOG_LOGGER_ERROR(logger, error.message());
				continue;
			}

			if(received > 0) {
				consume_datagram(std::span(
						unreliable_receive_buffer.data(),
						received));
			}
		}
	}

	awaitable client_session::write_datagram(
			const std::span<const std::byte> buffer) {

		if(const auto error = co_await unreliable.write(
				boost::asio::const_buffer(buffer.data(), buffer.size()))) {

			SPDLOG_LOGGER_ERROR(logger, error.message());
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

		transport.close();

		datagram_active = false;

		co_await session::close();
	}

	// ReSharper disable once CppMemberFunctionMayBeStatic
	awaitable client_session::handle(const protocol::null&) {
		co_return;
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

	// ReSharper disable once CppMemberFunctionMayBeConst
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
