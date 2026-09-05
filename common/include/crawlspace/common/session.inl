#pragma once

#include <crawlspace/common/async.hpp>
#include <crawlspace/common/session.hpp>

#include <boost/asio/read.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/asio/write.hpp>

#include <boost/type_index.hpp>

#include <boost/uuid/uuid_io.hpp>

#include <sodium/utils.h>

// TODO(Emily): Cryptography should probably be pulled out of line.

namespace crawlspace {
	static constexpr auto cryptographic_exchange_error =
			"cryptographic exchange failed";

	static constexpr auto cryptographic_request_error =
			"invalid cryptographic request";

	static constexpr std::uint64_t datagram_key_id = 1;
	// ReSharper disable once CppTemplateArgumentsCanBeDeduced
	static constexpr std::array<
			char,
			crypto_kdf_CONTEXTBYTES> datagram_context_string{ "crwl-dg" };

	template<typename child, typename transport>
	session<child, transport>::session(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::thread_pool& io_pool,
			transport&& reliable) :
			logger(logger),
			fiber_name(profile::unique_fiber_name("session")),
			strand(make_strand(
					io_pool,
					fiber_name.c_str(),
					profile::group::session)),
			packet_resource(pools::packet()),
			reliable(std::move(reliable)),
			buffer(
					(std::numeric_limits<std::size_t>::max)(),
					pool_allocator<char>{ packet_resource }),
			schedule_next(true),
			secure{},
			schedule_finish_secure(false),
			notify_on_close(false),
			authorized(false),
			guest(false),
			stage(session_stage::idle) {}

	template<typename child, typename transport>
	session<child, transport>::~session() = default;

	template<typename child, typename transport>
	template<unsigned char tag>
	std::optional<std::size_t> session<child, transport>::encrypt(
			const std::span<std::byte> ciphertext,
			const std::span<const std::byte> plaintext) {

		CRAWLSPACE_PROFILE_ZONE_VAR_NAMED_COLORED(
				zone,
				"crypto::secretstream push",
				profile::color::crypto,
				profile::parameter::crypto_zones());

		CRAWLSPACE_PROFILE_ZONE_VALUE_VAR(zone, plaintext.size());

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

		// ReSharper disable once CppRedundantCastExpression
		return static_cast<std::size_t>(encrypted_length);
	}

	template<typename child, typename transport>
	std::optional<std::size_t> session<child, transport>::decrypt(
			const std::span<std::byte> plaintext,
			const std::span<const std::byte> ciphertext) {

		CRAWLSPACE_PROFILE_ZONE_VAR_NAMED_COLORED(
				zone,
				"crypto::secretstream pull",
				profile::color::crypto,
				profile::parameter::crypto_zones());

		CRAWLSPACE_PROFILE_ZONE_VALUE_VAR(zone, ciphertext.size());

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

		// ReSharper disable once CppRedundantCastExpression
		return static_cast<std::size_t>(decrypted_length);
	}

	template<typename child, typename transport>
	template<typename type>
	[[nodiscard]]
	std::optional<type> session<child, transport>::get() {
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

	template<typename child, typename transport>
	[[nodiscard]]
	std::optional<byte_buffer>
			session<child, transport>::get_bytes(const std::size_t length) {

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"session::get_bytes",
				profile::color::session);

		CRAWLSPACE_PROFILE_ZONE_VALUE(length);

		byte_buffer result(length, packet_resource);

		if(secure.stage == secure_stage::encrypted) {
			const std::size_t size = length + protocol::ciphertext_overhead;
			byte_buffer intermediate(size, packet_resource);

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

	template<typename child, typename transport>
	template<typename type, typename child_delayed>
	requires has_handler<child_delayed, type>
	awaitable session<child, transport>::invoke_handler(const type& packet) {
		co_await static_cast<child*>(this)->handle(packet);
	}

	template<typename child, typename transport>
	template<typename type, typename child_delayed>
	requires (!has_handler<child_delayed, type>)
	awaitable session<child, transport>::invoke_handler(const type&) {
		SPDLOG_LOGGER_ERROR(
				logger,
				"'{}' does not allow '{}'",
				boost::typeindex::type_id_with_cvr<child>().pretty_name(),
				boost::typeindex::type_id_with_cvr<type>().pretty_name());

		co_return;
	}

	template<typename child, typename transport>
	template<typename type, typename child_delayed>
	requires has_freeform_handler<child_delayed, type>
	awaitable session<child, transport>::invoke_handler(
			const type& packet,
			const std::span<const std::byte> freeform) {

		co_await static_cast<child*>(this)->handle(packet, freeform);
	}

	template<typename child, typename transport>
	template<typename type, typename child_delayed>
	requires (!has_freeform_handler<child_delayed, type>)
	awaitable session<child, transport>::invoke_handler(
			const type&,
			std::span<const std::byte>) {

		SPDLOG_LOGGER_ERROR(
				logger,
				"'{}' does not allow '{}'",
				boost::typeindex::type_id_with_cvr<child>().pretty_name(),
				boost::typeindex::type_id_with_cvr<type>().pretty_name());

		co_return;
	}

	template<typename child, typename transport>
	template<typename type>
	boost::asio::awaitable<bool> session<child, transport>::read() {
		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"session::read",
				profile::color::session);

		constexpr auto profile_name =
				magic_enum::enum_name(protocol::type_from_data<type>);

		CRAWLSPACE_PROFILE_ZONE_NAME(profile_name.data(), profile_name.size());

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

		if(co_await reliable.read(buffer, get_transfer_size<type>())) {
			schedule_next = false;
			co_return false;
		}

		{
			const std::size_t received = sizeof(type) +
					(secure.stage == secure_stage::encrypted ?
							protocol::ciphertext_overhead :
							0);

			CRAWLSPACE_PROFILE_ZONE_VALUE(received);
			profile::counters::bytes_read.add(
					static_cast<std::int64_t>(received));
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

			if(co_await reliable.read(
					buffer,
					boost::asio::transfer_exactly(transfer))) {

				schedule_next = false;
				co_return false;
			}

			profile::counters::bytes_read.add(
					static_cast<std::int64_t>(transfer));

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

	template<typename child, typename transport>
	template<typename type>
	bool session<child, transport>::check_packet_stage() {
		constexpr auto type_name =
				magic_enum::enum_name(protocol::type_from_data<type>);

		if(!authorized && !boost::mp11::mp_contains<
				protocol::pre_authorize_packets,
				type>::value) {

			SPDLOG_LOGGER_ERROR(
					logger,
					"packet type '{}' not allowed pre-authorization",
					type_name);

			profile::counters::packets_rejected.add();

			return false;
		}

		if(authorized && boost::mp11::mp_contains<
				protocol::authorized_disallowed_packets,
				type>::value) {

			SPDLOG_LOGGER_ERROR(
					logger,
					"packet type '{}' not allowed post-authorization",
					type_name);

			profile::counters::packets_rejected.add();

			return false;
		}

		if(guest && boost::mp11::mp_contains<
			protocol::guest_disallowed_packets,
			type>::value) {

			SPDLOG_LOGGER_ERROR(
					logger,
					"packet type '{}' not allowed as a guest client",
					type_name);

			profile::counters::packets_rejected.add();

			return false;
		}

		return true;
	}

	template<typename child, typename transport>
	template<typename type, bool do_encrypt, bool end_secure>
	awaitable session<child, transport>::send(
			const type& packet,
			const std::span<const std::byte> freeform) {

		static_assert(!end_secure || (end_secure && do_encrypt));

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"session::send",
				profile::color::session);

		constexpr auto profile_name =
				magic_enum::enum_name(protocol::type_from_data<type>);

		CRAWLSPACE_PROFILE_ZONE_NAME(profile_name.data(), profile_name.size());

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

		CRAWLSPACE_PROFILE_ZONE_VALUE(size);

		profile::counters::packets_sent.add();
		profile::counters::bytes_sent.add(static_cast<std::int64_t>(size));

		byte_buffer data(size, packet_resource);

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
						data.begin() +
								sizeof(protocol::packet_header) +
								sizeof(type));
			}
		}

		SPDLOG_LOGGER_TRACE(
				logger,
				"dispatching write for packet type '{}'",
				magic_enum::enum_name(header.type));

		if constexpr(end_secure) secure.stage = secure_stage::unencrypted;

		const auto error = co_await reliable.write(
				boost::asio::const_buffer(data.data(), data.size()));

		if(error) SPDLOG_LOGGER_ERROR(logger, error.message());
	}

	template<typename child, typename transport>
	awaitable session<child, transport>::begin_secure() {
		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"crypto::begin secure",
				profile::color::crypto);

		auto self = this->shared_from_this();

		if(crypto_kx_keypair(
				reinterpret_cast<unsigned char*>(secure.public_key.data()),
				reinterpret_cast<unsigned char*>(secure.private_key.data())) == -1) {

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

	template<typename child, typename transport>
	awaitable session<child, transport>::close() {
		auto self = this->shared_from_this();

		if(!reliable.alive()) co_return;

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

		reliable.close();

		SPDLOG_LOGGER_INFO(logger, "terminated connection");
	}

	template<typename child, typename transport>
	awaitable session<child, transport>::listen() {
		auto self = this->shared_from_this();

		profile::name_current_thread("asio io", profile::group::io);
		profile::counters::sessions.add();

		try {
			while(schedule_next) {
				if(schedule_finish_secure) {
					secure.stage = secure_stage::unencrypted;
					schedule_finish_secure = false;
				}

				if(co_await reliable.read(
						buffer,
						get_transfer_size<protocol::packet_header>())) {

					notify_on_close = false;
					break;
				}

				const auto header = get<protocol::packet_header>();
				if(!header) break;

				co_await dispatch(header.value());
			}
		}
		catch(const boost::system::system_error& error) {
			notify_on_close = false;

			if(error.code() != boost::asio::error::operation_aborted &&
					error.code() != boost::asio::error::eof) {

				SPDLOG_LOGGER_ERROR(logger, "{}", error.what());
			}
		}

		profile::counters::sessions.remove();

		co_await static_cast<child*>(this)->close();
	}

	template<typename child, typename transport>
	bool session<child, transport>::alive() const {
		return reliable.alive();
	}

	template<typename child, typename transport>
	strand_type
			session<child, transport>::get_strand() {

		return strand;
	}

	template<typename child, typename transport>
	// Failure in datagram transmission is silently dropped.
	bool session<child, transport>::consume_datagram(
			const std::span<const std::byte> raw) {

		CRAWLSPACE_PROFILE_ZONE_VAR_NAMED_COLORED(
				zone,
				"net::datagram consume",
				profile::color::net,
				profile::parameter::datagram_zones());

		CRAWLSPACE_PROFILE_ZONE_VALUE_VAR(zone, raw.size());

		if(!secure.have_datagram_key) return false;

		constexpr std::size_t datagram_overhead =
				sizeof(protocol::datagram_header) +
				sizeof(protocol::datagram_footer);

		if(raw.size() < datagram_overhead) {
			CRAWLSPACE_PROFILE_ZONE_COLOR_VAR(zone, profile::color::error);
			profile::counters::datagram_malformed.add();

			return false;
		}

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

			CRAWLSPACE_PROFILE_ZONE_COLOR_VAR(zone, profile::color::error);
			profile::counters::datagram_tag_failures.add();

			return false;
		}

		if(header->sequence == 0) {
			CRAWLSPACE_PROFILE_ZONE_COLOR_VAR(zone, profile::color::error);
			profile::counters::datagram_malformed.add();

			return false;
		}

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

			if(offset >= protocol::rfc4303_width) {
				CRAWLSPACE_PROFILE_ZONE_COLOR_VAR(zone, profile::color::error);
				profile::counters::datagram_replays.add();

				return false;
			}

			const auto bit = static_cast<protocol::rfc4303_type>(1) << offset;
			if(secure.datagram_receive_window_mask & bit) {
				CRAWLSPACE_PROFILE_ZONE_COLOR_VAR(zone, profile::color::error);
				profile::counters::datagram_replays.add();

				return false;
			}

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

	template<typename child, typename transport>
	template<typename type>
	decltype(boost::asio::transfer_exactly(0))
			session<child, transport>::get_transfer_size() const {

		return boost::asio::transfer_exactly(
				sizeof(type) +
				(secure.stage == secure_stage::encrypted ?
						protocol::ciphertext_overhead :
						0));
	}

	template<typename child, typename transport>
	awaitable session<child, transport>::dispatch(
			const protocol::packet_header& header) {

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"session::dispatch",
				profile::color::session);

		{
			const auto name = magic_enum::enum_name(header.type);
			CRAWLSPACE_PROFILE_ZONE_NAME(name.data(), name.size());
		}

		profile::counters::packets_read.add();

		fu2::unique_function<awaitable()> deferred;
		bool found = false;

		// TODO(Emily): This ends up allocating coro frames for every packet
		//              read<>(), as as mp_for_each<protocol::datagram_packets>
		//              make a better solution. Can also filter down by
		//              direction.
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

			CRAWLSPACE_PROFILE_ZONE_COLOR(profile::color::error);
			profile::counters::packets_invalid.add();

			co_return;
		}

		co_await deferred();
	}

	template<typename child, typename transport>
	bool session<child, transport>::populate_datagram_keys() {
		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"crypto::kdf derive",
				profile::color::crypto);

		if(!secure.have_datagram_key) {
			if(crypto_kdf_derive_from_key(
					reinterpret_cast<unsigned char*>(secure.datagram_receive_key.data()),
					secure.datagram_receive_key.size(),
					datagram_key_id,
					datagram_context_string.data(),
					reinterpret_cast<unsigned char*>(secure.receive_key.data())) == -1) {

				SPDLOG_LOGGER_ERROR(logger, cryptographic_exchange_error);
				schedule_next = false;
				return false;
			}

			if(crypto_kdf_derive_from_key(
					reinterpret_cast<unsigned char*>(secure.datagram_transmit_key.data()),
					secure.datagram_transmit_key.size(),
					datagram_key_id,
					datagram_context_string.data(),
					reinterpret_cast<unsigned char*>(secure.transmit_key.data())) == -1) {

				SPDLOG_LOGGER_ERROR(logger, cryptographic_exchange_error);
				schedule_next = false;
				return false;
			}

			secure.have_datagram_key = true;
		}

		return true;
	}

	template<typename child, typename transport>
	bool session<child, transport>::compute_datagram_tag(
			protocol::authorization_tag& out,
			const protocol::derived_key& key,
			const protocol::datagram_header& header,
			const std::span<const std::byte> data) {

		CRAWLSPACE_PROFILE_ZONE_VAR_NAMED_COLORED(
				zone,
				"crypto::hmac tag",
				profile::color::crypto,
				profile::parameter::crypto_zones());

		CRAWLSPACE_PROFILE_ZONE_VALUE_VAR(zone, data.size());

		crypto_auth_hmacsha512256_state state{};

		return crypto_auth_hmacsha512256_init(&state, reinterpret_cast<const unsigned char*>(key.data()), key.size()) != -1 &&
				crypto_auth_hmacsha512256_update(&state, reinterpret_cast<const unsigned char*>(header.uuid.data()), header.uuid.size()) != -1 &&
				crypto_auth_hmacsha512256_update(&state, reinterpret_cast<const unsigned char*>(&header.sequence), sizeof(header.sequence)) != -1 &&
				crypto_auth_hmacsha512256_update(&state, reinterpret_cast<const unsigned char*>(&header.header.type), sizeof(header.header.type)) != -1 &&
				crypto_auth_hmacsha512256_update(&state, reinterpret_cast<const unsigned char*>(data.data()), data.size()) != -1 &&
				crypto_auth_hmacsha512256_final(&state, reinterpret_cast<unsigned char*>(out.data())) != -1;
	}

	template<typename child, typename transport>
	template<typename type>
	std::unique_ptr<byte_buffer>
			session<child, transport>::make_datagram(
			const type& packet) {

		static_assert(
				boost::mp11::mp_contains<
						protocol::datagram_packets,
						type>::value,
				"packet type is not registered as a datagram packet");

		CRAWLSPACE_PROFILE_ZONE_VAR_NAMED_COLORED(
				zone,
				"net::datagram build",
				profile::color::net,
				profile::parameter::datagram_zones());

		[[maybe_unused]]
		constexpr auto profile_name = magic_enum::enum_name(
				protocol::type_from_data<type>);

		CRAWLSPACE_PROFILE_ZONE_NAME_VAR(
				zone,
				profile_name.data(),
				profile_name.size());

		constexpr std::size_t size =
				sizeof(protocol::datagram_header) +
				sizeof(type) +
				sizeof(protocol::datagram_footer);

		++secure.datagram_send_sequence;

		auto data = std::make_unique<byte_buffer>(size, packet_resource);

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

	template<typename child, typename transport>
	template<typename type>
	awaitable session<child, transport>::send_datagram(const type& packet) {
		co_await static_cast<child*>(this)->write_datagram(
				std::span(*make_datagram(packet)));
	}

	template<typename child, typename transport>
	template<typename type>
	requires has_handler<child, type>
	void session<child, transport>::invoke_datagram_handler(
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

	template<typename child, typename transport>
	template<typename type>
	requires (!has_handler<child, type>)
	void session<child, transport>::invoke_datagram_handler(
			const std::span<const std::byte>) {

		SPDLOG_LOGGER_ERROR(
				logger,
				"'{}' does not allow '{}'",
				boost::typeindex::type_id_with_cvr<child>().pretty_name(),
				boost::typeindex::type_id_with_cvr<type>().pretty_name());
	}

	template<typename child, typename transport>
	[[gnu::used]]
	awaitable session<child, transport>::handle(
			const protocol::begin_secure_session_request& request) {

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"crypto::kx server session keys",
				profile::color::crypto);

		auto self = this->shared_from_this();

		if(secure.stage != secure_stage::unencrypted) {
			SPDLOG_LOGGER_ERROR(logger, cryptographic_request_error);
			co_await close();
			co_return;
		}

		if(crypto_kx_keypair(
				reinterpret_cast<unsigned char*>(secure.public_key.data()),
				reinterpret_cast<unsigned char*>(secure.private_key.data())) == -1) {

			SPDLOG_LOGGER_ERROR(logger, cryptographic_exchange_error);
			co_await close();
			co_return;
		}

		if(crypto_kx_server_session_keys(
				reinterpret_cast<unsigned char*>(secure.receive_key.data()),
				reinterpret_cast<unsigned char*>(secure.transmit_key.data()),
				reinterpret_cast<unsigned char*>(secure.public_key.data()),
				reinterpret_cast<unsigned char*>(secure.private_key.data()),
				reinterpret_cast<const unsigned char*>(request.client_public_key.data())) == -1) {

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

	template<typename child, typename transport>
	[[gnu::used]]
	awaitable session<child, transport>::handle(
			const protocol::begin_secure_session_response& response) {

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"crypto::kx client session keys",
				profile::color::crypto);

		auto self = this->shared_from_this();

		if(secure.stage != secure_stage::handshake) {
			SPDLOG_LOGGER_ERROR(logger, cryptographic_request_error);
			co_await close();
			co_return;
		}

		if(crypto_kx_client_session_keys(
				reinterpret_cast<unsigned char*>(secure.receive_key.data()),
				reinterpret_cast<unsigned char*>(secure.transmit_key.data()),
				reinterpret_cast<unsigned char*>(secure.public_key.data()),
				reinterpret_cast<unsigned char*>(secure.private_key.data()),
				reinterpret_cast<const unsigned char*>(response.server_public_key.data())) == -1) {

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
				reinterpret_cast<unsigned char*>(header.data()),
				reinterpret_cast<unsigned char*>(secure.transmit_key.data())) == -1) {

			SPDLOG_LOGGER_ERROR(logger, cryptographic_exchange_error);
			co_await close();
			co_return;
		}

		co_await send<protocol::begin_secure_session_stream>({ header });
	}

	template<typename child, typename transport>
	awaitable session<child, transport>::handle(
			const protocol::begin_secure_session_stream& stream) {

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"crypto::secretstream init pull",
				profile::color::crypto);

		auto self = this->shared_from_this();

		if(secure.stage != secure_stage::handshake) {
			SPDLOG_LOGGER_ERROR(logger, cryptographic_request_error);
			co_await close();
			co_return;
		}

		if(crypto_secretstream_xchacha20poly1305_init_pull(
				&secure.stream,
				reinterpret_cast<const unsigned char*>(stream.header.data()),
				reinterpret_cast<unsigned char*>(secure.receive_key.data())) == -1) {

			SPDLOG_LOGGER_ERROR(logger, cryptographic_exchange_error);
			co_await close();
			co_return;
		}

		secure.stage = secure_stage::encrypted;
		co_await send<protocol::begin_secure_session_stream_response>({});
	}

	template<typename child, typename transport>
	awaitable session<child, transport>::handle(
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
