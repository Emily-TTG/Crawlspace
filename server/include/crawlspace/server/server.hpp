#pragma once

#include <crawlspace/server/state.hpp>
#include <crawlspace/server/datagram.hpp>

#include <crawlspace/common/log.hpp>
#include <crawlspace/common/session.hpp>

#include <crawlspace/net/transport.hpp>

#include <boost/asio/ip/udp.hpp>
#include <boost/asio/signal_set.hpp>

namespace crawlspace::server {
	class server_session :
			public session<server_session, net::native_reliable_transport> {

		friend session;
		friend datagram_listener;

		using session::handle;
		using session::consume_datagram;

	private:
		server_state& state;
		datagram_listener& listener;

		boost::uuids::uuid uuid;

		boost::asio::ip::udp::endpoint datagram_endpoint;

	public:
		server_session(
				const std::shared_ptr<spdlog::logger>&,
				net::native_reliable_transport&&,
				server_state&,
				datagram_listener&);

		server_session(const server_session&) = delete;
		server_session& operator=(const server_session&) noexcept = delete;

		server_session(server_session&&) noexcept = delete;
		server_session& operator=(server_session&&) noexcept = delete;

	public:
		awaitable write_datagram(std::span<const std::byte>) const;

	protected:
		void consume_datagram(
				std::span<const std::byte>,
				const boost::asio::ip::udp::endpoint&);

		[[gnu::used]]
		awaitable handle(
				const protocol::authorize&,
				std::span<const std::byte>);

		[[gnu::used]]
		awaitable handle(const protocol::authorize_guest&);

		[[gnu::used]]
		awaitable handle(
				const protocol::client_message&,
				std::span<const std::byte>);

		[[gnu::used]]
		awaitable handle(const protocol::null&);
	};

	class server {
	private:
		std::shared_ptr<spdlog::logger> server_logger;
		std::shared_ptr<spdlog::logger> session_logger;

		server_state& state;

		boost::asio::ip::tcp::acceptor acceptor;
		datagram_listener listener;

		boost::asio::signal_set signal_set;

		boost::container::stable_vector<
				std::shared_ptr<server_session>> sessions;

	public:
		server(
				boost::asio::io_context&,
				boost::asio::ip::port_type,
				server_state&,
				const logger_config&);

		~server();

		server(const server&) = delete;
		server& operator=(const server&) noexcept = delete;

		server(server&&) noexcept = delete;
		server& operator=(server&&) noexcept = delete;

	private:
		void accept();

	public:
		void listen();

		void shutdown();
	};
}

namespace crawlspace {
	extern template class session<
			server::server_session,
			net::native_reliable_transport>;
}
