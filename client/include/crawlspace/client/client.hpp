#pragma once

#include <crawlspace/common/session.hpp>

#include <crawlspace/net/transport.hpp>

#include <boost/asio/awaitable.hpp>

namespace crawlspace::client {
	using connect_result = std::pair<
			net::reliable_transport,
			net::unreliable_transport>;

	[[nodiscard]]
	boost::outcome_v2::result<connect_result, boost::system::error_code>
			connect(
			const std::shared_ptr<spdlog::logger>&,
			boost::asio::thread_pool&,
			std::string_view,
			boost::asio::ip::port_type);

	class client_session :
			public session<client_session, net::reliable_transport> {

		friend session;

		using session::handle;

	private:
		boost::uuids::uuid uuid;

		net::unreliable_transport unreliable;
		std::array<
				std::byte,
				protocol::datagram_max_size> unreliable_receive_buffer;

		boost::asio::steady_timer authorized_signal;

		bool datagram_active;

	public:
		client_session(
				const std::shared_ptr<spdlog::logger>&,
				boost::asio::thread_pool&,
				connect_result&&);

	public:
		awaitable start();
		awaitable listen_datagram();

		awaitable write_datagram(std::span<const std::byte>);

		awaitable close();

	public:
		awaitable authorize(std::string_view, std::string_view);
		awaitable authorize_guest();

		awaitable await_authorized();

		awaitable send_message(std::string_view);

	protected:
		[[gnu::used]]
		awaitable handle(const protocol::null&);

		[[gnu::used]]
		awaitable handle(const protocol::authorize_response&);

		[[gnu::used]]
		awaitable handle(const protocol::authorize_failure&);

		[[gnu::used]]
		awaitable handle(const protocol::terminate&);
	};
}

namespace crawlspace {
	extern template class session<
			client::client_session,
			net::reliable_transport>;
}
