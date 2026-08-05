#pragma once

#include <crawlspace/common/async.hpp>
#include <crawlspace/common/protocol.hpp>

#include <boost/asio/awaitable.hpp>
#include <boost/asio/completion_condition.hpp>
#include <boost/asio/streambuf.hpp>
#include <boost/asio/thread_pool.hpp>

namespace crawlspace {
	template<typename type, typename parameter>
	concept has_handler = requires(type instance, parameter value) {
			{ instance.handle(value) } -> std::same_as<awaitable>;
	};

	template<typename type, typename parameter>
	concept has_freeform_handler = requires(
			type instance,
			parameter value,
			std::span<const std::byte> freeform) {

			{ instance.handle(value, freeform) } -> std::same_as<awaitable>;
	};

	enum class secure_stage {
		unencrypted,
		handshake,
		encrypted
	};

	struct secure_session {
		secure_stage stage;

		protocol::public_key public_key;
		protocol::private_key private_key;

		protocol::session_key transmit_key;
		protocol::session_key receive_key;

		crypto_secretstream_xchacha20poly1305_state stream;

		bool have_datagram_key;
		protocol::derived_key datagram_transmit_key;
		protocol::derived_key datagram_receive_key;

		protocol::rfc4303_type datagram_send_sequence;
		protocol::rfc4303_type datagram_receive_window_top;
		protocol::rfc4303_type datagram_receive_window_mask;
	};

	// TODO(Emily): Timeout session reads.
	// TODO(Emily): Boost.Pool allocation for packet read/send buffer --
	//				https://github.com/microsoft/mimalloc backend?
	// TODO(Emily): ASIO `recycling_allocator` for coro frames.
	template<typename child, typename transport>
	class session : public std::enable_shared_from_this<child> {
		friend child;

		enum class session_stage {
			idle,
			joining_world,
			in_world
		};

	protected:
		std::shared_ptr<spdlog::logger> logger;

		strand_type strand;

		transport reliable;
		boost::asio::streambuf buffer;

		bool schedule_next;

		secure_session secure;
		bool schedule_finish_secure;
		fu2::unique_function<void()> secure_callback;

		bool notify_on_close;

		bool authorized;
		bool guest;

		session_stage stage;

	protected:
		session(
				const std::shared_ptr<spdlog::logger>&,
				boost::asio::thread_pool&,
				transport&&);

	public:
		~session();

		session(const session&) = delete;
		session& operator=(const session&) noexcept = delete;

		session(session&&) noexcept = delete;
		session& operator=(session&&) noexcept = delete;

	private:
		template<unsigned char>
		std::optional<std::size_t> encrypt(
				std::span<std::byte>,
				std::span<const std::byte>);

		std::optional<std::size_t> decrypt(
				std::span<std::byte>,
				std::span<const std::byte>);

		template<typename type>
		[[nodiscard]]
		std::optional<type> get();

		[[nodiscard]]
		std::optional<std::pmr::vector<std::byte>> get_bytes(std::size_t);

		template<typename type, typename child_delayed = child>
		requires has_handler<child_delayed, type>
		awaitable invoke_handler(const type&);

		template<typename type, typename child_delayed = child>
		requires (!has_handler<child_delayed, type>)
		awaitable invoke_handler(const type&);

		template<typename type, typename child_delayed = child>
		requires has_freeform_handler<child_delayed, type>
		awaitable invoke_handler(const type&, std::span<const std::byte>);

		template<typename type, typename child_delayed = child>
		requires (!has_freeform_handler<child_delayed, type>)
		awaitable invoke_handler(const type&, std::span<const std::byte>);

		template<typename type>
		boost::asio::awaitable<bool> read();

		template<typename type>
		bool check_packet_stage();

	public:
		template<typename type, bool = false, bool = false>
		awaitable send(
				const type&,
				std::span<const char> = {});

		template<typename type>
		awaitable send_datagram(const type&);

		awaitable begin_secure();
		awaitable close();

		awaitable listen();

		[[nodiscard]]
		bool alive() const;

		[[nodiscard]]
		strand_type get_strand();

	protected:
		bool consume_datagram(std::span<const std::byte>);

	private:
		template<typename type>
		[[nodiscard]]
		decltype(boost::asio::transfer_exactly(0)) get_transfer_size() const;

		awaitable dispatch(const protocol::packet_header&);

		bool populate_datagram_keys();

		static bool compute_datagram_tag(
				protocol::authorization_tag&,
				const protocol::derived_key&,
				const protocol::datagram_header&,
				std::span<const std::byte>);

		template<typename type>
		[[nodiscard]]
		std::unique_ptr<std::pmr::vector<std::byte>> make_datagram(const type&);

		template<typename type>
		requires has_handler<child, type>
		void invoke_datagram_handler(std::span<const std::byte>);

		template<typename type>
		requires (!has_handler<child, type>)
		void invoke_datagram_handler(std::span<const std::byte>);

	protected:
		[[gnu::used]]
		awaitable handle(const protocol::begin_secure_session_request&);

		[[gnu::used]]
		awaitable handle(const protocol::begin_secure_session_response&);

		[[gnu::used]]
		awaitable handle(const protocol::begin_secure_session_stream&);

		[[gnu::used]]
		awaitable handle(
				const protocol::begin_secure_session_stream_response&);
	};
}
