#pragma once

#include <crawlspace/server/state.hpp>

#include <crawlspace/common/protocol.hpp>
#include <crawlspace/common/net.hpp>

#include <boost/asio/awaitable.hpp>
#include <boost/asio/ip/udp.hpp>

namespace crawlspace::server {
	class datagram_listener {
	private:
		std::shared_ptr<spdlog::logger> logger;
		server_state& state;

		/*
		 * TODO(Emily): When splitting across threads for receive in the
		 *				future.
		 * socket->set_option(boost::asio::udp::socket::reuse_address(true));
		 */
		//
		boost::asio::ip::udp::socket socket;
		boost::asio::ip::udp::endpoint sender_endpoint;
		std::array<std::byte, protocol::datagram_max_size> receive_buffer;

	public:
		datagram_listener(
				const std::shared_ptr<spdlog::logger>&,
				boost::asio::io_context&,
				std::uint16_t,
				server_state&);

		datagram_listener(const datagram_listener&) = delete;
		datagram_listener& operator=(const datagram_listener&) noexcept = delete;

		datagram_listener(datagram_listener&&) noexcept = delete;
		datagram_listener& operator=(datagram_listener&&) noexcept = delete;

	public:
		awaitable listen();
		awaitable send_to(
				const boost::asio::ip::udp::endpoint&,
				std::unique_ptr<std::pmr::vector<std::byte>>);

		void close();
	};
}
