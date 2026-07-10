#pragma once

#include <crawlspace/server/state.hpp>

#include <crawlspace/common/protocol.hpp>
#include <crawlspace/common/net.hpp>

#include <crawlspace/net/transport.hpp>

#include <boost/asio/strand.hpp>
#include <boost/asio/thread_pool.hpp>

#include <boost/asio/ip/udp.hpp>

namespace crawlspace::server {
	class datagram_listener {
	private:
		std::shared_ptr<spdlog::logger> logger;
		server_state& state;

		boost::asio::strand<boost::asio::thread_pool::executor_type> strand;

		/*
		 * TODO(Emily): When splitting across threads for receive in the
		 *				future.
		 * socket->set_option(boost::asio::udp::socket::reuse_address(true));
		 */
		//
		net::native_unreliable_transport transport;
		std::array<std::byte, protocol::datagram_max_size> receive_buffer;

	public:
		datagram_listener(
				const std::shared_ptr<spdlog::logger>&,
				boost::asio::thread_pool&,
				boost::asio::ip::port_type,
				server_state&);

		datagram_listener(const datagram_listener&) = delete;

		datagram_listener& operator=(
				const datagram_listener&) noexcept = delete;

		datagram_listener(datagram_listener&&) noexcept = delete;
		datagram_listener& operator=(datagram_listener&&) noexcept = delete;

	public:
		awaitable listen();

		awaitable write(
				const boost::asio::ip::udp::endpoint&,
				std::span<const std::byte>);

		void close();
	};
}
