#pragma once

#include <crawlspace/common/allocator.hpp>

#include <crawlspace/common/async.hpp>

#include <boost/asio/completion_condition.hpp>
#include <boost/asio/streambuf.hpp>

#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/ip/udp.hpp>

#include <boost/url/url.hpp>

namespace crawlspace::net {
	class native_reliable_transport {
	private:
		std::shared_ptr<spdlog::logger> logger;

		std::reference_wrapper<boost::asio::thread_pool> pool;

		boost::asio::ip::tcp::socket socket;

	public:
		explicit native_reliable_transport(
				const std::shared_ptr<spdlog::logger>&,
				boost::asio::thread_pool&,
				boost::asio::ip::tcp::socket&&);

	public:
		~native_reliable_transport();

		native_reliable_transport(const native_reliable_transport&) = delete;
		native_reliable_transport& operator=(
				const native_reliable_transport&) noexcept = delete;

		native_reliable_transport(native_reliable_transport&&) noexcept;
		native_reliable_transport& operator=(
				native_reliable_transport&&) noexcept;

	public:
		[[nodiscard]]
		boost::asio::awaitable<boost::system::error_code> read(
				packet_streambuf&,
				decltype(boost::asio::transfer_exactly(0)));

		[[nodiscard]]
		boost::asio::awaitable<boost::system::error_code> write(
				const boost::asio::const_buffer&);

		void close();

		[[nodiscard]]
		bool alive() const;

		[[nodiscard]]
		boost::asio::ip::tcp::endpoint get_remote_endpoint() const;

		[[nodiscard]]
		boost::asio::thread_pool& get_executor() const;
	};

	class native_unreliable_transport {
	public:
		struct read_result {
			std::size_t received;
			boost::asio::ip::udp::endpoint sender;
			boost::system::error_code error;
		};

	private:
		std::shared_ptr<spdlog::logger> logger;

		boost::asio::ip::udp::socket socket;
		boost::asio::ip::udp::endpoint default_remote{};

	public:
		static std::size_t get_socket_concurrency(std::size_t);

	public:
		explicit native_unreliable_transport(
				const std::shared_ptr<spdlog::logger>&,
				boost::asio::thread_pool&);

	public:
		~native_unreliable_transport();

		native_unreliable_transport(
				const native_unreliable_transport&) = delete;

		native_unreliable_transport& operator=(
				const native_unreliable_transport&) noexcept = delete;

		native_unreliable_transport(native_unreliable_transport&&) noexcept;
		native_unreliable_transport& operator=(
				native_unreliable_transport&&) noexcept;

	private:
		[[nodiscard]]
		boost::system::error_code set_reuse_port();

	public:
		[[nodiscard]]
		boost::asio::awaitable<read_result> read(std::span<std::byte>);

		[[nodiscard]]
		boost::asio::awaitable<boost::system::error_code> write(
				const boost::asio::const_buffer&,
				const boost::asio::ip::udp::endpoint&);

		[[nodiscard]]
		boost::asio::awaitable<boost::system::error_code> write(
				const boost::asio::const_buffer&);

		boost::system::error_code bind(
				const boost::asio::ip::address&,
				boost::asio::ip::port_type,
				bool = false);

		void set_default_remote(
				const boost::asio::ip::address&,
				boost::asio::ip::port_type);

		void close();

		[[nodiscard]]
		bool alive() const;
	};

	using reliable_transport = native_reliable_transport;
	using unreliable_transport = native_unreliable_transport;

	using resolve_result = boost::outcome_v2::result<
			std::vector<boost::asio::ip::tcp::endpoint>,
			boost::system::error_code>;

	namespace resolve_flags {
		enum [[clang::enum_extensibility(closed), clang::flag_enum]] type {
			none = 0,
			filter_endpoints = 1,
			allow_local_peer = 1 << 1
		};

		[[nodiscard]]
		type operator|(type, type);

		[[nodiscard]]
		type operator&(type, type);
	}

	[[nodiscard]]
	boost::asio::awaitable<resolve_result> resolve_url(
			boost::asio::ip::tcp::resolver&,
			boost::urls::url,
			boost::asio::ip::port_type,
			const std::shared_ptr<spdlog::logger>&,
			resolve_flags::type = resolve_flags::filter_endpoints);
}
