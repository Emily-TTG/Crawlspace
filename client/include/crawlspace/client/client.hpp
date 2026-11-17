#pragma once

#include <crawlspace/common/session.hpp>

#include <../../../../common/platform/native/include/crawlspace/common/transport.hpp>
#include <crawlspace/common/web.hpp>

#include <boost/asio/awaitable.hpp>

#include <boost/url/url.hpp>

namespace crawlspace::client {
	using transport_pair = std::pair<
			net::reliable_transport,
			net::unreliable_transport>;

	using result_pair = boost::outcome_v2::result<transport_pair>;
	struct connect_result : result_pair {
		// Needs to be default constructible for `co_spawn`.
		connect_result() : result_pair(boost::system::error_code{}) {}
		// ReSharper disable once CppNonExplicitConvertingConstructor
		connect_result(transport_pair&& pair) : result_pair(std::move(pair)) {}
		// ReSharper disable once CppNonExplicitConvertingConstructor
		connect_result(const boost::system::error_code& error) :
				result_pair(error) {}
	};

	[[nodiscard]]
	boost::asio::awaitable<connect_result> connect(
			const std::shared_ptr<spdlog::logger>&,
			boost::asio::thread_pool&,
			boost::urls::url);

	class client_session :
			public session<client_session, net::reliable_transport> {

		friend session;

	public:
		using session::handle;

	private:
		boost::uuids::uuid uuid;

		net::unreliable_transport unreliable;
		std::array<
				std::byte,
				protocol::datagram_max_size> unreliable_receive_buffer;

		boost::asio::steady_timer authorized_signal;

		bool datagram_active;

		boost::unordered::pmr::unordered_flat_map<
				boost::urls::url,
				web_connection> web_connections;

	public:
		client_session(
				const std::shared_ptr<spdlog::logger>&,
				boost::asio::thread_pool&,
				transport_pair&&);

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

		awaitable join_world(boost::urls::url_view);
		awaitable leave_world();

	public:
		[[gnu::used]]
		awaitable handle(const protocol::null&);

		[[gnu::used]]
		awaitable handle(const protocol::authorize_response&);

		[[gnu::used]]
		awaitable handle(const protocol::authorize_failure&);

		[[gnu::used]]
		awaitable handle(const protocol::terminate&);

		[[gnu::used]]
		awaitable handle(const protocol::request_world_join_failure&);

		[[gnu::used]]
		awaitable handle(
				const protocol::request_world_join_response&,
				std::span<const std::byte>);
	};
}

namespace crawlspace {
	extern template class session<
			client::client_session,
			net::reliable_transport>;
}
