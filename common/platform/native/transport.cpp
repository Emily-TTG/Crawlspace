#include <crawlspace/net/iana.inl>
#include <crawlspace/net/transport.hpp>

#include <boost/asio/read.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/asio/write.hpp>

#include <boost/asio/ip/network_v4.hpp>
#include <boost/asio/ip/network_v6.hpp>

namespace crawlspace::net {
	native_reliable_transport::native_reliable_transport(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::thread_pool& pool,
			boost::asio::ip::tcp::socket&& socket) :
			logger(logger),
			pool(pool),
			socket(std::move(socket)) {}

	native_reliable_transport::~native_reliable_transport() = default;

	native_reliable_transport::native_reliable_transport(
			native_reliable_transport&&) noexcept = default;

	native_reliable_transport& native_reliable_transport::operator=(
			native_reliable_transport&&) noexcept = default;

	boost::asio::awaitable<boost::system::error_code>
			native_reliable_transport::read(
			boost::asio::streambuf& buffer,
			const decltype(boost::asio::transfer_exactly(0)) size) {

		boost::system::error_code error{};
		co_await boost::asio::async_read(
				socket,
				buffer,
				size,
				boost::asio::redirect_error(
						boost::asio::use_awaitable,
						error));

		co_return error;
	}

	boost::asio::awaitable<boost::system::error_code>
			native_reliable_transport::write(
			const boost::asio::const_buffer& buffer) {

		boost::system::error_code error{};
		co_await boost::asio::async_write(
				socket,
				buffer,
				boost::asio::redirect_error(
						boost::asio::use_awaitable,
						error));

		co_return error;
	}

	void native_reliable_transport::close() {
		boost::system::error_code error{};

		if(socket.shutdown(boost::asio::socket_base::shutdown_both, error)) {
			SPDLOG_LOGGER_ERROR(logger, error.message());
		}

		if(socket.close(error)) {
			SPDLOG_LOGGER_ERROR(logger, error.message());
		}
	}

	bool native_reliable_transport::alive() const {
		return socket.is_open();
	}

	boost::asio::ip::tcp::endpoint
			native_reliable_transport::get_remote_endpoint() const {

		return socket.remote_endpoint();
	}

	boost::asio::thread_pool& native_reliable_transport::get_executor() const {
		return pool.get();
	}

	native_unreliable_transport::native_unreliable_transport(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::thread_pool& io_pool) :
			logger(logger),
			socket(io_pool) {}

	native_unreliable_transport::~native_unreliable_transport() = default;

	native_unreliable_transport::native_unreliable_transport(
			native_unreliable_transport&&) noexcept = default;

	native_unreliable_transport& native_unreliable_transport::operator=(
			native_unreliable_transport&&) noexcept = default;

	boost::asio::awaitable<native_unreliable_transport::read_result>
			native_unreliable_transport::read(
			const std::span<std::byte> buffer) {

		read_result result{};
		result.received = co_await socket.async_receive_from(
				boost::asio::mutable_buffer(buffer.data(), buffer.size()),
				result.sender,
				boost::asio::redirect_error(
						boost::asio::use_awaitable,
						result.error));

		co_return result;
	}

	boost::asio::awaitable<boost::system::error_code>
			native_unreliable_transport::write(
			const boost::asio::const_buffer& buffer,
			const boost::asio::ip::udp::endpoint& endpoint) {

		boost::system::error_code error{};
		co_await socket.async_send_to(
				buffer,
				endpoint,
				boost::asio::redirect_error(
						boost::asio::use_awaitable,
						error));

		co_return error;
	}

	boost::asio::awaitable<boost::system::error_code>
			native_unreliable_transport::write(
			const boost::asio::const_buffer& buffer) {

		co_return co_await write(buffer, default_remote);
	}

	boost::system::error_code native_unreliable_transport::bind(
			const boost::asio::ip::address& address,
			const boost::asio::ip::port_type port,
			const bool reuse_port) {

		boost::system::error_code error{};

		if(socket.open(boost::asio::ip::udp::v4(), error)) {
			return error;
		}

		if(reuse_port) {
			if((error = set_reuse_port())) {
				return error;
			}
		}

		if(socket.bind(
				boost::asio::ip::udp::endpoint(address, port),
				error)) {

			return error;
		}

		return {};
	}

	void native_unreliable_transport::set_default_remote(
			const boost::asio::ip::address& address,
			const boost::asio::ip::port_type port) {

		default_remote = boost::asio::ip::udp::endpoint(address, port);
	}

	void native_unreliable_transport::close() {
		boost::system::error_code error{};

		if(socket.shutdown(boost::asio::socket_base::shutdown_both, error)) {
			SPDLOG_LOGGER_ERROR(logger, error.message());
		}

		if(socket.close(error)) {
			SPDLOG_LOGGER_ERROR(logger, error.message());
		}
	}

	bool native_unreliable_transport::alive() const {
		return socket.is_open();
	}

	static bool is_local_peer(const boost::asio::ip::address& address) {
		if(address.is_v6()) {
			if(const auto& v6 = address.to_v6(); v6.is_v4_mapped()) {
				return boost::asio::ip::make_address_v4(
						boost::asio::ip::v4_mapped,
						v6).is_loopback();
			}
		}

		return address.is_loopback();
	}

	static bool is_forbidden(
			const boost::asio::ip::address& address,
			const bool allow_local_peer) {

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"net::filter endpoint",
				profile::color::net);

		if(allow_local_peer && is_local_peer(address)) return false;

		if(address.is_loopback() ||
				address.is_multicast() ||
				address.is_unspecified()) {

			return true;
		}

		if(address.is_v6()) {
			const auto& v6 = address.to_v6();

			// Don't let people smuggle v4 through v6.
			if(v6.is_v4_mapped()) {
				return is_forbidden(
						boost::asio::ip::make_address_v4(
								boost::asio::ip::v4_mapped,
								v6),
						allow_local_peer);
			}

			if(v6.is_link_local()) return true;

			const auto host = boost::asio::ip::make_network_v6(
					address.to_v6(),
					128);

			return std::ranges::any_of(ipv6_blocks, [&](const auto& block) {
					return host.is_subnet_of(block);
			});
		}

		const auto host = make_network_v4(address.to_v4(), 32);
		return std::ranges::any_of(ipv4_blocks, [&](const auto& block) {
				return host.is_subnet_of(block);
		});
	}

	namespace resolve_flags {
		type operator|(const type left, const type right) {
			return static_cast<type>(
					magic_enum::enum_underlying(left) |
					magic_enum::enum_underlying(right));
		}

		type operator&(const type left, const type right) {
			return static_cast<type>(
					magic_enum::enum_underlying(left) &
					magic_enum::enum_underlying(right));
		}
	}

	boost::asio::awaitable<resolve_result> resolve_url(
			boost::asio::ip::tcp::resolver& resolver,
			const boost::urls::url url,
			const boost::asio::ip::port_type default_port,
			const std::shared_ptr<spdlog::logger>& logger,
			const resolve_flags::type flags) {

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"net::resolve",
				profile::color::net);

		CRAWLSPACE_PROFILE_ZONE_TEXT(url.buffer().data(), url.buffer().size());

		boost::system::error_code error{};

		const auto default_port_buffer = std::to_string(default_port);

		const auto port = url.has_port() ?
				url.port() :
				boost::core::string_view(default_port_buffer);

		const auto resolved = co_await resolver.async_resolve(
				url.host_address(),
				port,
				boost::asio::redirect_error(
						boost::asio::use_awaitable,
						error));

		if(error) co_return error;

		auto allowed = resolved
				| std::views::transform([](const auto& entry) {
					return entry.endpoint();
				})
				| std::views::filter([flags](const auto& endpoint) {
					return !(flags & resolve_flags::filter_endpoints) ||
							!is_forbidden(
									endpoint.address(),
									flags & resolve_flags::allow_local_peer);
				})
				| std::ranges::to<std::vector>();

		if(allowed.empty()) {
			SPDLOG_LOGGER_ERROR(
					logger,
					"resolving '{}' yielded no valid endpoints",
					url.buffer());

			co_return boost::system::errc::make_error_code(
					boost::system::errc::operation_not_permitted);
		}

		co_return allowed;
	}
}
