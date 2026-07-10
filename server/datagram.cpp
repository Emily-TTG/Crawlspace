#include <crawlspace/server/datagram.hpp>
#include <crawlspace/server/server.hpp>

#include <crawlspace/common/async.inl>

#include <boost/uuid/uuid_io.hpp>

namespace crawlspace::server {
	datagram_listener::datagram_listener(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::thread_pool& io_pool,
			const boost::asio::ip::port_type port,
			server_state& state) :
			logger(logger),
			state(state),
			strand(io_pool.get_executor()),
			transport(logger, io_pool) {

		if(const auto error = transport.bind(
				boost::asio::ip::address_v4::any(), port)) {

			throw boost::system::system_error(error);
		}
	}

	awaitable datagram_listener::listen() {
		while(transport.alive()) {
			auto datagram = std::make_shared<
					std::array<std::byte, protocol::datagram_max_size>>();

			const auto [ received, sender, error ] =
					co_await coroutine::spawn_awaitable(
							strand,
							transport.read(*datagram));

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

			const auto* header =
					reinterpret_cast<const protocol::datagram_header*>(
							datagram->data());

			const boost::uuids::uuid uuid =
					protocol::from_network_uuid(header->uuid);

			state.sessions.visit(
					uuid,
					[&](auto& entry) {
						auto session = entry.second;
						boost::asio::post(
								session->get_strand(),
								[session, sender, received,
										datagram = std::move(datagram)] {

									session->consume_datagram(
											std::span(
													datagram->data(), received),
											sender);
								});
					});
		}
	}

	awaitable datagram_listener::write(
			const boost::asio::ip::udp::endpoint& endpoint,
			const std::span<const std::byte> buffer) {

		if(const auto error = co_await coroutine::spawn_awaitable(
				strand,
				transport.write(
						boost::asio::const_buffer(
								buffer.data(),
								buffer.size()),
						endpoint))) {

			SPDLOG_LOGGER_ERROR(logger, error.message());
		}
	}

	void datagram_listener::close() {
		transport.close();
	}
}
