#pragma once

#include <crawlspace/common/async.hpp>
#include <crawlspace/common/protocol.hpp>

#include <crawlspace/net/transport.hpp>

#include <boost/asio/thread_pool.hpp>

#include <boost/asio/ip/udp.hpp>

namespace crawlspace::server {
	struct server_state;

	class datagram_listener {
	private:
		struct shard {
			std::reference_wrapper<net::native_unreliable_transport> transport;
			std::reference_wrapper<strand_type> read_strand;
			std::reference_wrapper<strand_type> write_strand;

			const char* frame;
		};

	private:
		std::shared_ptr<spdlog::logger> logger;
		server_state& state;

		std::vector<std::string> read_strand_names;
		std::vector<std::string> write_strand_names;
		std::vector<std::string> frame_names;

		std::vector<std::unique_ptr<net::native_unreliable_transport>> sockets;
		// TODO(Emily): Give all read strands their own endpoint->session cache
		//              fetched from `state.sessions` on new endpoint. Reduces
		//              contention on main session store.
		std::vector<std::unique_ptr<strand_type>> read_strands;
		std::vector<std::unique_ptr<strand_type>> write_strands;
		std::vector<shard> shards;

	public:
		datagram_listener(
				const std::shared_ptr<spdlog::logger>&,
				boost::asio::thread_pool&,
				boost::asio::ip::port_type,
				server_state&,
				std::size_t);

		datagram_listener(const datagram_listener&) = delete;

		datagram_listener& operator=(
				const datagram_listener&) noexcept = delete;

		datagram_listener(datagram_listener&&) noexcept = delete;
		datagram_listener& operator=(datagram_listener&&) noexcept = delete;

	public:
		void run();

		[[nodiscard]]
		awaitable write(
				const boost::asio::ip::udp::endpoint&,
				std::span<const std::byte>) const;

		void close() const;

	private:
		awaitable listen(const shard&);
	};
}
