#include <crawlspace/client/client.hpp>

#include <crawlspace/common/async.inl>
#include <crawlspace/common/session.inl>

namespace crawlspace {
	template class session<client::client_session, net::reliable_transport>;
}

namespace crawlspace::client {
	client_session::client_session(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::thread_pool& io_pool,
			transport_pair&& connection) :
			session(
					logger,
					io_pool,
					std::move(std::get<net::reliable_transport>(connection))),
			unreliable(std::move(
					std::get<net::unreliable_transport>(connection))),
			unreliable_receive_buffer{},
			authorized_signal(
					strand,
					boost::asio::steady_timer::time_point::max()),
			datagram_active{ false } {

		notify_on_close = false;
	}

	awaitable client_session::start() {
		auto self = this->shared_from_this();

		const auto endpoint = reliable.get_remote_endpoint();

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
				profile::counters::datagrams_read.add();
				profile::counters::datagram_bytes_read.add(
						static_cast<std::int64_t>(received));

				consume_datagram(std::span(
						unreliable_receive_buffer.data(),
						received));
			}
		}
	}

	awaitable client_session::write_datagram(
			const std::span<const std::byte> buffer) {

		profile::counters::datagrams_sent.add();
		profile::counters::datagram_bytes_sent.add(
				static_cast<std::int64_t>(buffer.size()));

		if(const auto error = co_await unreliable.write(
				boost::asio::const_buffer(buffer.data(), buffer.size()))) {

			SPDLOG_LOGGER_ERROR(logger, error.message());
		}
	}

	awaitable client_session::close() {
		auto self = this->shared_from_this();

		reliable.close();
		unreliable.close();

		datagram_active = false;

		co_await session::close();
	}

	awaitable client_session::authorize(
			const std::string_view username,
			const std::string_view password) {

		co_await coroutine::spawn_awaitable(
				strand,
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
							protocol::freeform_from_string(password));
				});

		co_return;
	}

	awaitable client_session::authorize_guest() {
		co_await coroutine::spawn_awaitable(
				strand,
				[&] -> awaitable {
					co_await begin_secure();
					co_await send<protocol::authorize_guest, true, true>({});
				});
	}

	awaitable client_session::await_authorized() {
		while(!authorized) {
			boost::system::error_code error{};
			co_await authorized_signal.async_wait(boost::asio::redirect_error(
					boost::asio::use_awaitable,
					error));
		}
	}

	awaitable client_session::send_message(const std::string_view message) {
		co_await send<protocol::client_message>(
				{ { static_cast<protocol::freeform_extent>(message.size()) } },
				protocol::freeform_from_string(message));
	}

	awaitable client_session::join_world(const boost::urls::url_view url) {
		co_await send<protocol::request_world_join>(
				{ { static_cast<protocol::freeform_extent>(url.size()) } },
				// TODO(Emily): Review general misuse of `url::data()` vs.
				//              `url::buffer()`.
				protocol::freeform_from_string(url.buffer()));
	}

	awaitable client_session::leave_world() {
		stage = session_stage::idle;

		web_connections.clear();
		co_await send<protocol::leave_world>({});
	}

	// ReSharper disable once CppMemberFunctionMayBeStatic
	awaitable client_session::handle(const protocol::null&) { // NOLINT(*-convert-member-functions-to-static)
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

		authorized = true;
		authorized_signal.cancel();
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

	awaitable client_session::handle(const protocol::terminate&) {
		SPDLOG_LOGGER_INFO(logger, "server terminated connection");

		co_await close();
	}

	// ReSharper disable once CppMemberFunctionMayBeConst
	awaitable client_session::handle(
			const protocol::request_world_join_failure& failure) {

		SPDLOG_LOGGER_ERROR(
				logger,
				"failed to join world: {}",
				magic_enum::enum_name(failure.reason));

		co_return;
	}

	awaitable client_session::handle(
			const protocol::request_world_join_response&,
			const std::span<const std::byte> proxied_url) {

		stage = session_stage::joining_world;

		SPDLOG_LOGGER_TRACE(
				logger,
				"fetching world data from '{}'...",
				protocol::string_from_freeform(proxied_url));

		co_return;
	}
}
