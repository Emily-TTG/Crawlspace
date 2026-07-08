#pragma once

#include <crawlspace/common/net.hpp>

#include <boost/asio/completion_condition.hpp>
#include <boost/asio/streambuf.hpp>

#include <boost/asio/ip/tcp.hpp>

namespace crawlspace::net {
	class native_transport {
	private:
		boost::asio::ip::tcp::socket socket;

	public:
		explicit native_transport(boost::asio::ip::tcp::socket&&);

	public:
		~native_transport();

		native_transport(const native_transport&) = delete;
		native_transport& operator=(const native_transport&) noexcept = delete;

		native_transport(native_transport&&) noexcept;
		native_transport& operator=(native_transport&&) noexcept;

	public:
		[[nodiscard]]
		boost::asio::awaitable<boost::system::error_code> read(
				boost::asio::streambuf&,
				decltype(boost::asio::transfer_exactly(0)));

		[[nodiscard]]
		boost::asio::awaitable<boost::system::error_code> write(
				const boost::asio::const_buffer&);

		[[nodiscard]]
		boost::system::error_code close();

		[[nodiscard]]
		bool alive() const;

		[[nodiscard]]
		boost::asio::any_io_executor get_executor();

		[[nodiscard]]
		boost::asio::ip::tcp::endpoint get_remote_endpoint() const;
	};

	using transport = native_transport;
}
