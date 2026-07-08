#include <crawlspace/server/datagram.hpp>
#include <crawlspace/server/server.hpp>

#include <boost/asio/io_context.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/use_awaitable.hpp>

#include <boost/uuid/uuid_io.hpp>

namespace crawlspace::server {
	datagram_listener::datagram_listener(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::io_context& context,
			const std::uint16_t port,
			server_state& state) :
			logger(logger),
			state(state),
			socket(
					context,
					boost::asio::ip::udp::endpoint(
							boost::asio::ip::udp::v4(),
							port)),
			receive_buffer{} {}

	awaitable datagram_listener::listen() {
		while(socket.is_open()) {
			boost::system::error_code error{};

			const std::size_t bytes_received =
					co_await socket.async_receive_from(
							boost::asio::buffer(receive_buffer),
							sender_endpoint,
							boost::asio::redirect_error(
									boost::asio::use_awaitable,
									error));

			if(error == boost::asio::error::operation_aborted) co_return;

			if(error) {
				SPDLOG_LOGGER_ERROR(logger, error.message());
				continue;
			}

			if(bytes_received <
					sizeof(protocol::datagram_header) +
					sizeof(protocol::datagram_footer)) {

				continue;
			}

			const auto* header =
					reinterpret_cast<
							const protocol::datagram_header*>(
									receive_buffer.data());

			const boost::uuids::uuid uuid =
					protocol::from_network_uuid(header->uuid);

			const auto endpoint = sender_endpoint;

			state.sessions.visit(
					uuid,
					[&](auto& entry) {
						entry.second.get().consume_datagram(
								std::span(
										receive_buffer.data(),
										bytes_received),
								endpoint);
					});
		}
	}

	awaitable datagram_listener::send_to(
			const boost::asio::ip::udp::endpoint& endpoint,
			// ReSharper disable once CppParameterMayBeConst
			std::unique_ptr<std::pmr::vector<std::byte>> buffer) {

		boost::system::error_code error{};
		co_await socket.async_send_to(
				boost::asio::const_buffer(buffer->data(), buffer->size()),
				endpoint,
				boost::asio::redirect_error(
						boost::asio::use_awaitable,
						error));

		if(error) SPDLOG_LOGGER_ERROR(logger, error.message());
	}

	void datagram_listener::close() {
		socket.close();
	}
}
