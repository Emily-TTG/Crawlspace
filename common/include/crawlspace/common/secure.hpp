#pragma once

#include <sodium/crypto_pwhash.h>
#include <sodium/crypto_kdf.h>
#include <sodium/crypto_kx.h>
#include <sodium/crypto_secretstream_xchacha20poly1305.h>
#include <sodium/crypto_auth.h>

#include <blake3.h>

namespace crawlspace::protocol {
	using public_key = std::array<std::byte, crypto_kx_PUBLICKEYBYTES>;
	using private_key = std::array<std::byte, crypto_kx_SECRETKEYBYTES>;

	using session_key = std::array<std::byte, crypto_kx_SESSIONKEYBYTES>;
	using secret_stream_header = std::array<
			std::byte,
			crypto_secretstream_xchacha20poly1305_HEADERBYTES>;

	using derived_key = std::array<std::byte, crypto_kdf_KEYBYTES>;

	using authorization_tag = std::array<std::byte, crypto_auth_BYTES>;

	using blake3_hash = std::array<std::byte, BLAKE3_OUT_LEN>;

	using rfc4303_type = std::uint64_t;
	static constexpr std::size_t rfc4303_width =
			std::numeric_limits<rfc4303_type>::digits;

	static constexpr std::size_t ciphertext_overhead =
			crypto_secretstream_xchacha20poly1305_ABYTES;

	struct [[gnu::packed]] begin_secure_session_request {
		public_key client_public_key;
	};

	struct [[gnu::packed]] begin_secure_session_response {
		public_key server_public_key;
	};

	struct [[gnu::packed]] begin_secure_session_stream {
		secret_stream_header header;
	};

	struct [[gnu::packed]] begin_secure_session_stream_response {};
}
