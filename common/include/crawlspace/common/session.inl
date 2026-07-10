#pragma once

#include <crawlspace/common/async.hpp>
#include <crawlspace/common/session.hpp>

#include <boost/asio/read.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/asio/write.hpp>

#include <boost/type_index.hpp>

#include <boost/uuid/uuid_io.hpp>

#include <sodium/core.h>
#include <sodium/utils.h>

namespace crawlspace {
	static constexpr auto cryptographic_exchange_error =
			"cryptographic exchange failed";

	static constexpr auto cryptographic_request_error =
			"invalid cryptographic request";

	static constexpr std::uint64_t udp_key_id = 1;
	static constexpr std::array<
			char,
			crypto_kdf_CONTEXTBYTES> datagram_context_string{ "crwl-dg" };

	template<typename child, typename net_transport>
	session<child, net_transport>::session(
			const std::shared_ptr<spdlog::logger>& logger,
			net_transport&& transport) :
			logger(logger),
			strand(transport.get_executor()),
			transport(std::move(transport)),
			schedule_next(true),
			secure{},
			schedule_finish_secure(false),
			notify_on_close(false),
			authorized(false),
			guest(false) {

		if(sodium_init() == -1) {
			throw std::runtime_error("failed to initialize libsodium");
		}
	}

	template<typename child, typename net_transport>
	session<child, net_transport>::~session() = default;

	template<typename child, typename net_transport>
	template<unsigned char tag>
	std::optional<std::size_t> session<child, net_transport>::encrypt(
			const std::span<std::byte> ciphertext,
			const std::span<const std::byte> plaintext) {

		unsigned long long encrypted_length{};

		if(crypto_secretstream_xchacha20poly1305_push(
				&secure.stream,
				reinterpret_cast<unsigned char*>(ciphertext.data()),
				&encrypted_length,
				reinterpret_cast<const unsigned char*>(plaintext.data()),
				plaintext.size(),
				nullptr,
				0,
				tag) == -1) {

			SPDLOG_LOGGER_ERROR(logger, cryptographic_exchange_error);
			schedule_next = false;

			return std::nullopt;
		}

		return static_cast<std::size_t>(encrypted_length);
	}

	template<typename child, typename net_transport>
	std::optional<std::size_t> session<child, net_transport>::decrypt(
			const std::span<std::byte> plaintext,
			const std::span<const std::byte> ciphertext) {

		unsigned long long decrypted_length{};
		unsigned char tag{};

		if(crypto_secretstream_xchacha20poly1305_pull(
				&secure.stream,
				reinterpret_cast<unsigned char*>(plaintext.data()),
				&decrypted_length,
				&tag,
				reinterpret_cast<const unsigned char*>(ciphertext.data()),
				ciphertext.size(),
				nullptr,
				0) == -1 || decrypted_length != plaintext.size()) {

			SPDLOG_LOGGER_ERROR(logger, cryptographic_exchange_error);
			schedule_next = false;
			return std::nullopt;
		}

		if(tag == crypto_secretstream_xchacha20poly1305_TAG_FINAL) {
			schedule_finish_secure = true;
		}

		return static_cast<std::size_t>(decrypted_length);
	}

	template<typename child, typename net_transport>
	template<typename type>
	[[nodiscard]]
	std::optional<type> session<child, net_transport>::get() {
		type result{};

		if(secure.stage == secure_stage::encrypted) {
			constexpr std::size_t size =
					sizeof(type) + protocol::ciphertext_overhead;

			std::array<std::byte, size> intermediate{};

			boost::asio::buffer_copy(
					boost::asio::buffer(
							intermediate.data(),
							intermediate.size()),
					buffer.data());

			buffer.consume(size);

			if(!decrypt(
					std::as_writable_bytes(std::span(&result, 1)),
					std::span(intermediate))) {

				return std::nullopt;
			}

			return result;
		}

		boost::asio::buffer_copy(
				boost::asio::buffer(&result, sizeof(type)),
				buffer.data());

		buffer.consume(sizeof(type));

		return result;
	}

	template<typename child, typename net_transport>
	[[nodiscard]]
	std::optional<std::pmr::vector<std::byte>>
			session<child, net_transport>::get_bytes(
			const std::size_t length) {

		std::pmr::vector<std::byte> result(length);

		if(secure.stage == secure_stage::encrypted) {
			const std::size_t size = length + protocol::ciphertext_overhead;
			std::pmr::vector<std::byte> intermediate(size);

			boost::asio::buffer_copy(
					boost::asio::buffer(
							intermediate.data(),
							intermediate.size()),
					buffer.data());

			buffer.consume(size);

			if(!decrypt(
					std::span(result),
					std::span<const std::byte>(intermediate))) {

				return std::nullopt;
			}

			return result;
		}

		boost::asio::buffer_copy(
				boost::asio::buffer(result.data(), length),
				buffer.data());

		buffer.consume(length);

		return result;
	}

	template<typename child, typename net_transport>
	template<typename type, typename child_delayed>
	requires has_handler<child_delayed, type>
	awaitable session<child, net_transport>::invoke_handler(
			const type& packet) {

		co_await static_cast<child*>(this)->handle(packet);
	}

	template<typename child, typename net_transport>
	template<typename type, typename child_delayed>
	requires (!has_handler<child_delayed, type>)
	awaitable session<child, net_transport>::invoke_handler(const type&) {
		SPDLOG_LOGGER_ERROR(
				logger,
				"'{}' does not allow '{}'",
				boost::typeindex::type_id_with_cvr<child>().pretty_name(),
				boost::typeindex::type_id_with_cvr<type>().pretty_name());

		co_return;
	}

	template<typename child, typename net_transport>
	template<typename type, typename child_delayed>
	requires has_freeform_handler<child_delayed, type>
	awaitable session<child, net_transport>::invoke_handler(
			const type& packet,
			const std::span<const std::byte> freeform) {

		co_await static_cast<child*>(this)->handle(packet, freeform);
	}

	template<typename child, typename net_transport>
	template<typename type, typename child_delayed>
	requires (!has_freeform_handler<child_delayed, type>)
	awaitable session<child, net_transport>::invoke_handler(
			const type&,
			std::span<const std::byte>) {

		SPDLOG_LOGGER_ERROR(
				logger,
				"'{}' does not allow '{}'",
				boost::typeindex::type_id_with_cvr<child>().pretty_name(),
				boost::typeindex::type_id_with_cvr<type>().pretty_name());

		co_return;
	}

	template<typename child, typename net_transport>
	template<typename type>
	boost::asio::awaitable<bool> session<child, net_transport>::read() {
		if constexpr(!std::is_same_v<protocol::packet_header, type> &&
				!boost::mp11::mp_contains<
						protocol::secure_handshake_packets,
						type>::value) {

			if(secure.stage == secure_stage::handshake) {
				SPDLOG_LOGGER_ERROR(logger, cryptographic_request_error);
				schedule_next = false;
				co_return false;
			}
		}

		if constexpr(!std::is_same_v<protocol::packet_header, type> &&
				!boost::mp11::mp_contains<
						protocol::secure_packets,
						type>::value) {

			if(secure.stage == secure_stage::encrypted) {
				SPDLOG_LOGGER_ERROR(logger, cryptographic_request_error);
				schedule_next = false;
				co_return false;
			}
		}

		if(co_await transport.read(buffer, get_transfer_size<type>())) {
			schedule_next = false;
			co_return false;
		}

		const auto packet = get<type>();
		if(!packet) co_return false;

		if constexpr(protocol::has_freeform<type>()) {
			const std::size_t length =
					protocol::freeform_of(packet.value()).length;

			const std::size_t transfer =
					length +
					(secure.stage == secure_stage::encrypted ?
							protocol::ciphertext_overhead :
							0);

			if(co_await transport.read(
					buffer,
					boost::asio::transfer_exactly(transfer))) {

				schedule_next = false;
				co_return false;
			}

			const auto freeform = get_bytes(length);
			if(!freeform) co_return false;

			if(!check_packet_stage<type>()) co_return false;

			co_await invoke_handler<type>(
					packet.value(),
					std::span(freeform.value()));
		}
		else {
			if(!check_packet_stage<type>()) co_return false;

			co_await invoke_handler<type>(packet.value());
		}

		co_return true;
	}

	template<typename child, typename net_transport>
	template<typename type>
	bool session<child, net_transport>::check_packet_stage() {
		constexpr auto type_name =
				magic_enum::enum_name(protocol::type_from_data<type>);

		if(!authorized && !boost::mp11::mp_contains<
				protocol::pre_authorize_packets,
				type>::value) {

			SPDLOG_LOGGER_ERROR(
					logger,
					"packet type '{}' not allowed pre-authorization",
					type_name);

			return false;
		}

		if(authorized && boost::mp11::mp_contains<
				protocol::authorized_disallowed_packets,
				type>::value) {

			SPDLOG_LOGGER_ERROR(
					logger,
					"packet type '{}' not allowed post-authorization",
					type_name);

			return false;
		}

		if(guest && boost::mp11::mp_contains<
			protocol::guest_disallowed_packets,
			type>::value) {

			SPDLOG_LOGGER_ERROR(
					logger,
					"packet type '{}' not allowed as a guest client",
					type_name);

			return false;
		}

		return true;
	}

	template<typename child, typename net_transport>
	template<typename type, bool do_encrypt, bool end_secure>
	awaitable session<child, net_transport>::send(
			const type& packet,
			const std::span<const char> freeform) {

		static_assert(!end_secure || (end_secure && do_encrypt));

		auto self = this->shared_from_this();

		if constexpr(do_encrypt) {
			if(secure.stage != secure_stage::encrypted) {
				SPDLOG_LOGGER_ERROR(logger, cryptographic_request_error);
				schedule_next = false;
				co_return;
			}
		}

		constexpr bool has_freeform = protocol::has_freeform<type>();
		if constexpr(has_freeform) {
			if(protocol::freeform_of(packet).length != freeform.size()) {
				SPDLOG_LOGGER_ERROR(
						logger,
						"freeform data length field does not match provided "
						"data");

				co_return;
			}
		}

		if(!check_packet_stage<type>()) co_return;

		constexpr std::size_t overhead = do_encrypt ?
				protocol::ciphertext_overhead :
				0;

		const std::size_t size =
				sizeof(protocol::packet_header) + overhead +
				sizeof(type) + overhead +
				(has_freeform ? freeform.size() + overhead : 0);

		std::pmr::vector<std::byte> data(size);

		constexpr protocol::packet_header header{
				protocol::type_from_data<type>
		};

		if constexpr(do_encrypt) {
			constexpr unsigned char tag = end_secure ?
					crypto_secretstream_xchacha20poly1305_TAG_FINAL :
					crypto_secretstream_xchacha20poly1305_TAG_MESSAGE;

			std::span span{ data.begin(), data.end() };

			auto result = encrypt<
					crypto_secretstream_xchacha20poly1305_TAG_MESSAGE>(
					span,
					std::as_bytes(std::span(&header, 1)));

			if(!result) co_return;

			span = span.subspan(result.value());
			result = encrypt<has_freeform ?
					crypto_secretstream_xchacha20poly1305_TAG_MESSAGE :
					tag>(
					span,
					std::as_bytes(std::span(&packet, 1)));

			if(!result) co_return;

			if constexpr(has_freeform) {
				span = span.subspan(result.value());

				result = encrypt<tag>(span, std::as_bytes(freeform));
				if(!result) co_return;
			}
		}
		else {
			std::ranges::copy(
					std::as_bytes(std::span(&header, 1)),
					data.begin());

			std::ranges::copy(
					std::as_bytes(std::span(&packet, 1)),
					data.begin() + sizeof(protocol::packet_header));

			if constexpr(has_freeform) {
				std::ranges::copy(
					std::as_bytes(freeform),
					data.begin() + sizeof(protocol::packet_header) + sizeof(type));
			}
		}

		SPDLOG_LOGGER_TRACE(
				logger,
				"dispatching write for packet type '{}'",
				magic_enum::enum_name(header.type));

		if constexpr(end_secure) secure.stage = secure_stage::unencrypted;

		const auto error = co_await transport.write(
				boost::asio::const_buffer(data.data(), data.size()));

		if(error) SPDLOG_LOGGER_ERROR(logger, error.message());
	}

	template<typename child, typename net_transport>
	awaitable session<child, net_transport>::begin_secure() {
		auto self = this->shared_from_this();

		if(crypto_kx_keypair(
				secure.public_key.data(),
				secure.private_key.data()) == -1) {

			SPDLOG_LOGGER_ERROR(logger, cryptographic_exchange_error);
			co_await close();
			co_return;
		}

		co_await send<protocol::begin_secure_session_request>({
				secure.public_key
		});

		secure.stage = secure_stage::handshake;

		co_await boost::asio::async_initiate<
				decltype(boost::asio::use_awaitable),
				void()>(
				[this](auto handler) {
					secure_callback = [handler = std::move(handler)]()
							mutable {

						std::move(handler)();
					};
				},
				boost::asio::use_awaitable);
	}

	template<typename child, typename net_transport>
	awaitable session<child, net_transport>::close() {
		auto self = this->shared_from_this();

		if(!transport.alive()) co_return;

		schedule_next = false;
		secure.stage = secure_stage::unencrypted;

		if(notify_on_close) {
			try {
				co_await send<protocol::terminate>({});
			}
			catch(const std::exception& exception) {
				SPDLOG_LOGGER_ERROR(
						logger,
						"failed to send terminate '{}'",
						exception.what());
			}
		}

		transport.close();
	}

	template<typename child, typename net_transport>
	awaitable session<child, net_transport>::listen() {
		auto self = this->shared_from_this();

		try {
			while(schedule_next) {
				if(schedule_finish_secure) {
					secure.stage = secure_stage::unencrypted;
					schedule_finish_secure = false;
				}

				if(co_await transport.read(
						buffer,
						get_transfer_size<protocol::packet_header>())) {

					break;
				}

				const auto header = get<protocol::packet_header>();
				if(!header) break;

				co_await dispatch(header.value());
			}
		}
		catch(const boost::system::system_error& error) {
			if(error.code() != boost::asio::error::operation_aborted &&
					error.code() != boost::asio::error::eof) {

				SPDLOG_LOGGER_ERROR(logger, "{}", error.what());
			}
		}

		co_await static_cast<child*>(this)->close();
	}

	template<typename child, typename net_transport>
	bool session<child, net_transport>::alive() const {
		return transport.alive();
	}

	template<typename child, typename net_transport>
	boost::asio::any_io_executor session<
			child,
			net_transport>::get_executor() {

		return transport.get_executor();
	}

	template<typename child, typename net_transport>
	// Failure in datagram transmission is silently dropped.
	bool session<child, net_transport>::consume_datagram(
			const std::span<const std::byte> raw) {

		if(!secure.have_datagram_key) return false;

		constexpr std::size_t datagram_overhead =
				sizeof(protocol::datagram_header) +
				sizeof(protocol::datagram_footer);

		if(raw.size() < datagram_overhead) return false;

		const auto* header = reinterpret_cast<
				const protocol::datagram_header*>(raw.data());

		const std::size_t data_size = raw.size() - datagram_overhead;
		const auto* data = raw.data() + sizeof(protocol::datagram_header);
		const auto* footer = reinterpret_cast<
				const protocol::datagram_footer*>(data + data_size);

		protocol::authorization_tag computed{};
		if(!compute_datagram_tag(
				computed,
				secure.datagram_receive_key,
				*header,
				std::span(data, data_size))) {

			return false;
		}

		if(sodium_memcmp(
				computed.data(),
				footer->tag.data(),
				computed.size()) != 0) {

			return false;
		}

		if(header->sequence == 0) return false;

		// https://datatracker.ietf.org/doc/html/rfc4303
		if(header->sequence > secure.datagram_receive_window_top) {
			const auto shift =
					header->sequence - secure.datagram_receive_window_top;

			secure.datagram_receive_window_mask =
					(shift >= protocol::rfc4303_width) ?
					1 :
					((secure.datagram_receive_window_mask << shift) | 1);

			secure.datagram_receive_window_top = header->sequence;
		}
		else {
			const auto offset =
					secure.datagram_receive_window_top - header->sequence;

			if(offset >= protocol::rfc4303_width) return false;

			const auto bit = static_cast<protocol::rfc4303_type>(1) << offset;
			if(secure.datagram_receive_window_mask & bit) return false;
			secure.datagram_receive_window_mask |= bit;
		}

		bool success = false;
		boost::mp11::mp_for_each<protocol::datagram_packets>(
				[&]<typename type>(type) {
					if(success) return;
					if(header->header.type != protocol::type_from_data<type>) {
						return;
					}

					if(data_size != sizeof(type)) return;

					SPDLOG_LOGGER_TRACE(
							logger,
							"dispatching datagram read for packet type '{}'",
							magic_enum::enum_name(header->header.type));

					invoke_datagram_handler<type>(std::span(data, data_size));
					success = true;
				});

		return success;
	}

	template<typename child, typename net_transport>
	template<typename type>
	decltype(boost::asio::transfer_exactly(0))
			session<child, net_transport>::get_transfer_size() const {

		return boost::asio::transfer_exactly(
				sizeof(type) +
				(secure.stage == secure_stage::encrypted ?
						protocol::ciphertext_overhead :
						0));
	}

	template<typename child, typename net_transport>
	awaitable session<child, net_transport>::dispatch(
			const protocol::packet_header& header) {

		fu2::unique_function<awaitable()> deferred;
		bool found = false;

		boost::mp11::mp_for_each<protocol::packet_types>(
				[&]<typename pair_type>(pair_type) {
					using data_type = boost::mp11::mp_second<pair_type>;

					if(!found && header.type ==
							protocol::type_from_data<data_type>) {

						SPDLOG_LOGGER_TRACE(
								logger,
								"dispatching read for packet type '{}'",
								magic_enum::enum_name(header.type));

						deferred = [this] -> awaitable {
							co_await this->read<data_type>();
						};

						found = true;
					}
		});

		if(!found) {
			SPDLOG_LOGGER_ERROR(
					logger,
					"invalid packet type '{}'",
					magic_enum::enum_underlying(header.type));

			co_return;
		}

		co_await deferred();
	}

	template<typename child, typename net_transport>
	bool session<child, net_transport>::populate_datagram_keys() {
		if(!secure.have_datagram_key) {
			if(crypto_kdf_derive_from_key(
					secure.datagram_receive_key.data(),
					secure.datagram_receive_key.size(),
					udp_key_id,
					datagram_context_string.data(),
					secure.receive_key.data()) == -1) {

				SPDLOG_LOGGER_ERROR(logger, cryptographic_exchange_error);
				schedule_next = false;
				return false;
			}

			if(crypto_kdf_derive_from_key(
					secure.datagram_transmit_key.data(),
					secure.datagram_transmit_key.size(),
					udp_key_id,
					datagram_context_string.data(),
					secure.transmit_key.data()) == -1) {

				SPDLOG_LOGGER_ERROR(logger, cryptographic_exchange_error);
				schedule_next = false;
				return false;
			}

			secure.have_datagram_key = true;
		}

		return true;
	}

	template<typename child, typename net_transport>
	bool session<child, net_transport>::compute_datagram_tag(
			protocol::authorization_tag& out,
			const protocol::derived_key& key,
			const protocol::datagram_header& header,
			const std::span<const std::byte> data) {

		crypto_auth_hmacsha512256_state state{};

		return crypto_auth_hmacsha512256_init(&state, key.data(), key.size()) != -1 &&
				crypto_auth_hmacsha512256_update(&state, reinterpret_cast<const unsigned char*>(header.uuid.data()), header.uuid.size()) != -1 &&
				crypto_auth_hmacsha512256_update(&state, reinterpret_cast<const unsigned char*>(&header.sequence), sizeof(header.sequence)) != -1 &&
				crypto_auth_hmacsha512256_update(&state, reinterpret_cast<const unsigned char*>(&header.header.type), sizeof(header.header.type)) != -1 &&
				crypto_auth_hmacsha512256_update(&state, reinterpret_cast<const unsigned char*>(data.data()), data.size()) != -1 &&
				crypto_auth_hmacsha512256_final(&state, out.data()) != -1;
	}

	template<typename child, typename net_transport>
	template<typename type>
	std::unique_ptr<std::pmr::vector<std::byte>>
			session<child, net_transport>::make_datagram(
			const type& packet) {

		static_assert(
				boost::mp11::mp_contains<
						protocol::datagram_packets,
						type>::value,
				"packet type is not registered as a datagram packet");

		constexpr std::size_t size =
				sizeof(protocol::datagram_header) +
				sizeof(type) +
				sizeof(protocol::datagram_footer);

		++secure.datagram_send_sequence;

		auto data = std::make_unique<std::pmr::vector<std::byte>>(size);

		auto* header = reinterpret_cast<protocol::datagram_header*>(
				data->data());

		header->uuid = protocol::to_network_uuid(
				static_cast<const child*>(this)->uuid);

		header->sequence = secure.datagram_send_sequence;
		header->header.type = protocol::type_from_data<type>;

		std::memcpy(
				data->data() + sizeof(protocol::datagram_header),
				&packet,
				sizeof(type));

		auto* footer = reinterpret_cast<protocol::datagram_footer*>(
				data->data() +
				sizeof(protocol::datagram_header) +
				sizeof(type));

		compute_datagram_tag(
				footer->tag,
				secure.datagram_transmit_key,
				*header,
				std::span(
						data->data() + sizeof(protocol::datagram_header),
						sizeof(type)));

		return data;
	}

	template<typename child, typename net_transport>
	template<typename type>
	awaitable session<child, net_transport>::send_datagram(
			const type& packet) {

		co_await static_cast<child*>(this)->write_datagram(
				std::span(*make_datagram(packet)));
	}

	template<typename child, typename net_transport>
	template<typename type>
	requires has_handler<child, type>
	void session<child, net_transport>::invoke_datagram_handler(
			const std::span<const std::byte> body) {

		type extracted{};
		std::memcpy(&extracted, body.data(), sizeof(type));

		auto self = this->shared_from_this();
		coroutine::spawn_detached(
				strand,
				[self, extracted]() -> awaitable {
					co_await self->handle(extracted);
				});
	}

	template<typename child, typename net_transport>
	template<typename type>
	requires (!has_handler<child, type>)
	void session<child, net_transport>::invoke_datagram_handler(
			const std::span<const std::byte>) {

		SPDLOG_LOGGER_ERROR(
				logger,
				"'{}' does not allow '{}'",
				boost::typeindex::type_id_with_cvr<child>().pretty_name(),
				boost::typeindex::type_id_with_cvr<type>().pretty_name());
	}

	template<typename child, typename net_transport>
	[[gnu::used]]
	awaitable session<child, net_transport>::handle(
			const protocol::begin_secure_session_request& request) {

		auto self = this->shared_from_this();

		if(secure.stage != secure_stage::unencrypted) {
			SPDLOG_LOGGER_ERROR(logger, cryptographic_request_error);
			co_await close();
			co_return;
		}

		if(crypto_kx_keypair(
				secure.public_key.data(),
				secure.private_key.data()) == -1) {

			SPDLOG_LOGGER_ERROR(logger, cryptographic_exchange_error);
			co_await close();
			co_return;
		}

		if(crypto_kx_server_session_keys(
				secure.receive_key.data(),
				secure.transmit_key.data(),
				secure.public_key.data(),
				secure.private_key.data(),
				request.client_public_key.data()) == -1) {

			SPDLOG_LOGGER_ERROR(logger, cryptographic_exchange_error);
			co_await close();
			co_return;
		}

		if(!populate_datagram_keys()) {
			co_await close();
			co_return;
		}

		co_await send<protocol::begin_secure_session_response>(
				{ secure.public_key });

		secure.stage = secure_stage::handshake;
	}

	template<typename child, typename net_transport>
	[[gnu::used]]
	awaitable session<child, net_transport>::handle(
			const protocol::begin_secure_session_response& response) {

		auto self = this->shared_from_this();

		if(secure.stage != secure_stage::handshake) {
			SPDLOG_LOGGER_ERROR(logger, cryptographic_request_error);
			co_await close();
			co_return;
		}

		if(crypto_kx_client_session_keys(
				secure.receive_key.data(),
				secure.transmit_key.data(),
				secure.public_key.data(),
				secure.private_key.data(),
				response.server_public_key.data()) == -1) {

			SPDLOG_LOGGER_ERROR(logger, cryptographic_exchange_error);
			co_await close();
			co_return;
		}

		if(!populate_datagram_keys()) {
			co_await close();
			co_return;
		}

		protocol::secret_stream_header header{};
		if(crypto_secretstream_xchacha20poly1305_init_push(
				&secure.stream,
				header.data(),
				secure.transmit_key.data()) == -1) {

			SPDLOG_LOGGER_ERROR(logger, cryptographic_exchange_error);
			co_await close();
			co_return;
		}

		co_await send<protocol::begin_secure_session_stream>({ header });
	}

	template<typename child, typename net_transport>
	awaitable session<child, net_transport>::handle(
			const protocol::begin_secure_session_stream& stream) {

		auto self = this->shared_from_this();

		if(secure.stage != secure_stage::handshake) {
			SPDLOG_LOGGER_ERROR(logger, cryptographic_request_error);
			co_await close();
			co_return;
		}

		if(crypto_secretstream_xchacha20poly1305_init_pull(
				&secure.stream,
				stream.header.data(),
				secure.receive_key.data()) == -1) {

			SPDLOG_LOGGER_ERROR(logger, cryptographic_exchange_error);
			co_await close();
			co_return;
		}

		secure.stage = secure_stage::encrypted;
		co_await send<protocol::begin_secure_session_stream_response>({});
	}

	template<typename child, typename net_transport>
	awaitable session<child, net_transport>::handle(
			const protocol::begin_secure_session_stream_response&) {

		auto self = this->shared_from_this();

		if(secure.stage != secure_stage::handshake) {
			SPDLOG_LOGGER_ERROR(logger, cryptographic_request_error);
			co_await close();
			co_return;
		}

		secure.stage = secure_stage::encrypted;
		if(secure_callback) {
			auto callback = std::move(secure_callback);
			secure_callback = {};
			callback();
		}

		co_return;
	}
}
