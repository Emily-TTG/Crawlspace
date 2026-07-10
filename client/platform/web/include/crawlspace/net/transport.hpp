#pragma once

#include <crawlspace/common/net.hpp>

#include <boost/asio/completion_condition.hpp>
#include <boost/asio/streambuf.hpp>

#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/ip/udp.hpp>

namespace crawlspace::net {
	class web_reliable_transport {
	private:
		std::shared_ptr<spdlog::logger> logger;

	public:
		explicit web_reliable_transport(
				const std::shared_ptr<spdlog::logger>&,
				boost::asio::ip::tcp::socket&&);

	public:
		~web_reliable_transport();

		web_reliable_transport(const web_reliable_transport&) = delete;
		web_reliable_transport& operator=(
				const web_reliable_transport&) noexcept = delete;

		web_reliable_transport(web_reliable_transport&&) noexcept;
		web_reliable_transport& operator=(web_reliable_transport&&) noexcept;

	public:
		[[nodiscard]]
		boost::asio::awaitable<boost::system::error_code> read(
				boost::asio::streambuf&,
				decltype(boost::asio::transfer_exactly(0)));

		[[nodiscard]]
		boost::asio::awaitable<boost::system::error_code> write(
				const boost::asio::const_buffer&);

		void close();

		[[nodiscard]]
		bool alive() const;

		[[nodiscard]]
		boost::asio::any_io_executor get_executor();
	};

	class web_unreliable_transport {
	public:
		struct read_result {
			std::size_t received;
			boost::asio::ip::udp::endpoint sender;
			boost::system::error_code error;
		};

	private:
		std::shared_ptr<spdlog::logger> logger;

	public:
		explicit web_unreliable_transport(
				const std::shared_ptr<spdlog::logger>&,
				const boost::asio::any_io_executor&);

	public:
		~web_unreliable_transport();

		web_unreliable_transport(
				const web_unreliable_transport&) = delete;

		web_unreliable_transport& operator=(
				const web_unreliable_transport&) noexcept = delete;

		web_unreliable_transport(web_unreliable_transport&&) noexcept;
		web_unreliable_transport& operator=(
				web_unreliable_transport&&) noexcept;

	public:
		[[nodiscard]]
		boost::asio::awaitable<read_result> read(std::span<std::byte>);

		[[nodiscard]]
		boost::asio::awaitable<boost::system::error_code> write(
				const boost::asio::const_buffer&);

		boost::system::error_code bind(
				const boost::asio::ip::address&,
				boost::asio::ip::port_type);

		void set_default_remote(
				const boost::asio::ip::address&,
				boost::asio::ip::port_type);

		void close();

		[[nodiscard]]
		bool alive() const;
	};

	using reliable_transport = web_reliable_transport;
	using unreliable_transport = web_unreliable_transport;
}
