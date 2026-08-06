#include <crawlspace/server/datagram.hpp>
#include <crawlspace/server/server.hpp>

#include <crawlspace/common/allocator.hpp>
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

		read_strand_names.reserve(socket_count);
		write_strand_names.reserve(socket_count);
		frame_names.reserve(socket_count);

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

			read_strand_names.push_back(
					std::format("datagram read {}", index));

			write_strand_names.push_back(
					std::format("datagram write {}", index));

			frame_names.push_back(std::format("datagram shard {}", index));

			read_strands.push_back(std::make_unique<strand_type>(make_strand(
					io_pool,
					read_strand_names.back().c_str(),
					profile::group::datagram)));

			write_strands.push_back(std::make_unique<strand_type>(make_strand(
					io_pool,
					write_strand_names.back().c_str(),
					profile::group::datagram)));
		}

		shards.reserve(count);

		for(std::size_t index = 0; index < count; ++index) {
			const std::size_t owner = index % socket_count;

			shards.push_back(shard{
					.transport = std::ref(*sockets[owner]),
					.read_strand = std::ref(*read_strands[owner]),
					.write_strand = std::ref(*write_strands[owner]),
					.frame = frame_names[owner].c_str()
			});
		}
	}

	void datagram_listener::run() {
		for(auto& shard : shards) {
			coroutine::spawn_detached(shard.read_strand.get(), listen(shard));
		}
	}

	awaitable datagram_listener::listen(const shard& shard) {
		profile::name_current_thread("asio io", profile::group::io);

		// TODO(Emily): Per-shard freelist for this.
		using datagram_buffer =
				std::array<std::byte, protocol::datagram_max_size>;

		while(shard.transport.get().alive()) {
			std::shared_ptr<datagram_buffer> datagram;

			{
				CRAWLSPACE_PROFILE_ZONE_VAR_NAMED_COLORED(
						buffer_zone,
						"net::datagram buffer",
						profile::color::allocator,
						profile::parameter::datagram_zones());

				datagram = std::allocate_shared<datagram_buffer>(
						pool_allocator<datagram_buffer>{ pools::packet() });
			}

			const auto [ received, sender, error ] =
					co_await shard.transport.get().read(*datagram);

			if(error == boost::asio::error::operation_aborted) co_return;

			CRAWLSPACE_PROFILE_FRAME_BEGIN(shard.frame);

			CRAWLSPACE_PROFILE_ZONE_VAR_NAMED_COLORED(
					zone,
					"net::datagram recv",
					profile::color::net,
					profile::parameter::datagram_zones());

			CRAWLSPACE_PROFILE_ZONE_VALUE_VAR(zone, received);

			if(error) {
				SPDLOG_LOGGER_ERROR(logger, error.message());
				CRAWLSPACE_PROFILE_FRAME_END(shard.frame);

				continue;
			}

			profile::counters::datagrams_read.add();
			profile::counters::datagram_bytes_read.add(
					static_cast<std::int64_t>(received));

			if(received <
					sizeof(protocol::datagram_header) +
					sizeof(protocol::datagram_footer)) {

				CRAWLSPACE_PROFILE_ZONE_COLOR_VAR(zone, profile::color::error);
				profile::counters::datagram_malformed.add();
				CRAWLSPACE_PROFILE_FRAME_END(shard.frame);

				continue;
			}

			{
				const auto* header = reinterpret_cast<
						const protocol::datagram_header*>(
						datagram->data());

				const boost::uuids::uuid uuid =
						protocol::from_network_uuid(header->uuid);

				CRAWLSPACE_PROFILE_ZONE_VAR_NAMED_COLORED(
					lookup_zone,
					"net::datagram session lookup",
					profile::color::net,
					profile::parameter::datagram_zones());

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

			CRAWLSPACE_PROFILE_FRAME_END(shard.frame);
		}
	}

	awaitable datagram_listener::write(
			const boost::asio::ip::udp::endpoint& endpoint,
			const std::span<const std::byte> buffer) const {

		CRAWLSPACE_PROFILE_ZONE_VAR_NAMED_COLORED(
				zone,
				"net::datagram send",
				profile::color::net,
				profile::parameter::datagram_zones());

		CRAWLSPACE_PROFILE_ZONE_VALUE_VAR(zone, buffer.size());

		profile::counters::datagrams_sent.add();
		profile::counters::datagram_bytes_sent.add(
				static_cast<std::int64_t>(buffer.size()));

		const std::size_t hash = endpoint.address().is_v4()
				? endpoint.address().to_v4().to_uint()
				: 0U;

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
