#pragma once

#include <crawlspace/server/state.hpp>
#include <crawlspace/server/datagram.hpp>

#include <crawlspace/common/session.hpp>

#include <crawlspace/net/transport.hpp>

#include <boost/asio/ip/udp.hpp>
#include <boost/asio/signal_set.hpp>
#include <boost/asio/steady_timer.hpp>

#include <tbb/concurrent_vector.h>

namespace crawlspace::server {
	class server_session :
			public session<server_session, net::native_reliable_transport> {

		friend session;
		friend datagram_listener;

	public:
		using session::handle;
		using session::consume_datagram;

	private:
		server_state& state;
		datagram_listener& listener;

		boost::uuids::uuid uuid;

		boost::asio::ip::udp::endpoint datagram_endpoint;

		std::shared_ptr<server_world> world;

	public:
		server_session(
				const std::shared_ptr<spdlog::logger>&,
				boost::asio::thread_pool&,
				server_state&,
				net::native_reliable_transport&&,
				datagram_listener&);

		~server_session();

		server_session(const server_session&) = delete;
		server_session& operator=(const server_session&) noexcept = delete;

		server_session(server_session&&) noexcept = delete;
		server_session& operator=(server_session&&) noexcept = delete;

	public:
		awaitable write_datagram(std::span<const std::byte>) const;

	public:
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
		awaitable handle(
				const protocol::request_world_join&,
				std::span<const std::byte>);

		[[gnu::used]]
		awaitable handle(const protocol::null&);
	};

	class server {
	private:
		std::shared_ptr<spdlog::logger> server_logger;
		std::shared_ptr<spdlog::logger> session_logger;

		boost::asio::thread_pool& io_pool;
		server_state& state;

		boost::asio::ip::tcp::acceptor acceptor;
		datagram_listener listener;

		boost::asio::signal_set signal_set;

#ifdef CRAWLSPACE_PROFILING
		boost::asio::steady_timer heap_timer;
#endif

		tbb::concurrent_vector<std::shared_ptr<server_session>> sessions;

	public:
		server(
				boost::asio::thread_pool&,
				server_state&,
				boost::asio::ip::port_type,
				std::size_t);

		~server();

		server(const server&) = delete;
		server& operator=(const server&) noexcept = delete;

		server(server&&) noexcept = delete;
		server& operator=(server&&) noexcept = delete;

	private:
		void accept();
#ifdef CRAWLSPACE_PROFILING
		void sample_heap();
#endif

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
