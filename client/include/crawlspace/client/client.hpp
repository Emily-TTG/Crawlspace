#pragma once

#include <crawlspace/common/session.hpp>

#include <crawlspace/net/transport.hpp>

#include <boost/asio/awaitable.hpp>
#include <boost/asio/ip/udp.hpp>

namespace crawlspace::client {
	[[nodiscard]]
	boost::outcome_v2::result<
			net::transport,
			boost::system::error_code> connect(
			boost::asio::io_context&,
			std::string_view,
			std::uint16_t);

	class client_session : public session<client_session, net::transport> {
		friend session;

		using session::handle;
		using session::send_datagram;

	private:
		boost::uuids::uuid uuid{};

		boost::asio::ip::udp::socket datagram_socket;
		boost::asio::ip::udp::endpoint server_datagram_endpoint{};
		boost::asio::ip::udp::endpoint sender_datagram_endpoint{};
		std::array<
				std::byte,
				protocol::datagram_max_size> datagram_receive_buffer{};

		bool datagram_active{ false };

	public:
		client_session(
				const std::shared_ptr<spdlog::logger>&,
				net::transport&&);

	public:
		awaitable start();
		awaitable listen_datagram();

		awaitable authorize(std::string_view, std::string_view);

		awaitable close();

	protected:
		[[gnu::used]]
		awaitable handle(const protocol::authorize_response&);

		[[gnu::used]]
		awaitable handle(const protocol::authorize_failure&);

		[[gnu::used]]
		awaitable handle(const protocol::terminate&);
	};
}

namespace crawlspace {
	extern template class session<client::client_session, net::transport>;
}
