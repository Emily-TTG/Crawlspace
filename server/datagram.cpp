#include <crawlspace/server/datagram.hpp>
#include <crawlspace/server/server.hpp>

#include <crawlspace/common/async.inl>

#include <boost/asio/bind_allocator.hpp>
#include <boost/asio/recycling_allocator.hpp>

#include <boost/uuid/uuid_io.hpp>

namespace crawlspace::server {
	datagram_listener::datagram_listener(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::thread_pool& io_pool,
			const boost::asio::ip::port_type port,
			server_state& state,
			const std::size_t concurrency) :
			logger(logger),
			state(state) {

		const auto count = std::max(concurrency, 1zu);

		const auto socket_count =
				net::native_unreliable_transport::get_socket_concurrency(
						count);

		sockets.reserve(socket_count);
		read_strands.reserve(socket_count);
		write_strands.reserve(socket_count);

		for(std::size_t index = 0; index < socket_count; ++index) {
			auto socket = std::make_unique<net::native_unreliable_transport>(
					logger,
					io_pool);

			if(const auto error = socket->bind(
					boost::asio::ip::address_v4::any(),
					port,
					socket_count > 1)) {

				throw boost::system::system_error(error);
			}

			sockets.push_back(std::move(socket));

			read_strands.push_back(std::make_unique<strand_type>(
					io_pool.get_executor()));

			write_strands.push_back(std::make_unique<strand_type>(
					io_pool.get_executor()));
		}

		shards.reserve(count);

		for(std::size_t index = 0; index < count; ++index) {
			const std::size_t owner = index % socket_count;

			shards.push_back(shard{
					.transport = std::ref(*sockets[owner]),
					.read_strand = std::ref(*read_strands[owner]),
					.write_strand = std::ref(*write_strands[owner]),
			});
		}
	}

	void datagram_listener::run() {
		for(auto& shard : shards) {
			coroutine::spawn_detached(shard.read_strand.get(), listen(shard));
		}
	}

	awaitable datagram_listener::listen(const shard& shard) {
		// TODO(Emily): Per-shard freelist for this.
		using datagram_buffer =
				std::array<std::byte, protocol::datagram_max_size>;

		while(shard.transport.get().alive()) {
			std::shared_ptr<datagram_buffer> datagram =
					std::make_shared<datagram_buffer>();

			const auto [ received, sender, error ] =
					co_await shard.transport.get().read(*datagram);

			if(error == boost::asio::error::operation_aborted) co_return;

			if(error) {
				SPDLOG_LOGGER_ERROR(logger, error.message());
				continue;
			}

			if(received <
					sizeof(protocol::datagram_header) +
					sizeof(protocol::datagram_footer)) {

				continue;
			}

			{
				const auto* header = reinterpret_cast<
						const protocol::datagram_header*>(
						datagram->data());

				const boost::uuids::uuid uuid =
						protocol::from_network_uuid(header->uuid);

				// TODO(Emily): This visitation scales very poorly.
				state.sessions.visit(
						uuid,
						[&](auto& entry) {
							auto session = entry.second;
							boost::asio::post(
									session->get_strand(),
									boost::asio::bind_allocator(
											boost::asio::recycling_allocator<
													void>{},
											[session, sender, received,
													datagram = std::move(
															datagram)] {

												session->consume_datagram(
														std::span(
																datagram->data(),
																received),
														sender);
											}));
						});
			}
		}
	}

	awaitable datagram_listener::write(
			const boost::asio::ip::udp::endpoint& endpoint,
			const std::span<const std::byte> buffer) const {

		const std::size_t hash = endpoint.address().is_v4() ?
				endpoint.address().to_v4().to_uint() :
				0U;

		auto& shard = shards[(hash ^ endpoint.port()) % shards.size()];

		if(const auto error = co_await coroutine::spawn_awaitable(
				shard.write_strand.get(),
				shard.transport.get().write(
						boost::asio::const_buffer(
								buffer.data(),
								buffer.size()),
						endpoint))) {

			SPDLOG_LOGGER_ERROR(logger, error.message());
		}
	}

	void datagram_listener::close() const {
		for(const auto& socket : sockets) {
			socket->close();
		}
	}
}
