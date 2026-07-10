#include <crawlspace/server/datagram.hpp>
#include <crawlspace/server/server.hpp>

#include <boost/uuid/uuid_io.hpp>

namespace crawlspace::server {
	datagram_listener::datagram_listener(
			const std::shared_ptr<spdlog::logger>& logger,
			const boost::asio::any_io_executor& executor,
			const boost::asio::ip::port_type port,
			server_state& state) :
			logger(logger),
			state(state),
			transport(logger, executor),
			receive_buffer{} {

		if(const auto error = transport.bind(
				boost::asio::ip::address_v4::any(), port)) {

			throw boost::system::system_error(error);
		}
	}

	awaitable datagram_listener::listen() {
		while(transport.alive()) {
			const auto [ received, sender, error ] =
					co_await transport.read(receive_buffer);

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
							receive_buffer.data());

			const boost::uuids::uuid uuid =
					protocol::from_network_uuid(header->uuid);

			state.sessions.visit(
					uuid,
					[&](auto& entry) {
						entry.second.get().consume_datagram(
								std::span(receive_buffer.data(), received),
								sender);
					});
		}
	}

	awaitable datagram_listener::write(
			const boost::asio::ip::udp::endpoint& endpoint,
			const std::span<const std::byte> buffer) {

		if(const auto error = co_await transport.write(
				boost::asio::const_buffer(buffer.data(), buffer.size()),
				endpoint)) {

			SPDLOG_LOGGER_ERROR(logger, error.message());
		}
	}

	void datagram_listener::close() {
		transport.close();
	}
}
