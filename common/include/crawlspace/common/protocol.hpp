#pragma once

#include <crawlspace/common/component.hpp>
#include <crawlspace/common/secure.hpp>

#include <boost/asio/ip/basic_endpoint.hpp>

#include <boost/uuid/uuid.hpp>

namespace crawlspace::protocol {
	static constexpr boost::asio::ip::port_type port = 2424;

	// TODO(Emily): This is maybe too big?
	static constexpr std::size_t datagram_max_size = 2048;

	using network_uuid = std::array<std::byte, sizeof(boost::uuids::uuid)>;

	// NOTE(Emily): PFR under GCC requires that packed field/member alignment
	//              matches.  Plain `std::uint32_t` is 4 whereas packed structs
	//              are 1.
	struct [[gnu::packed]] network_entity { std::uint32_t id; };

	using network_username = std::array<char, CRAWLSPACE_USERNAME_MAX>;

	using freeform_extent = std::uint16_t;

	struct [[gnu::packed]] network_vec3 { float x, y, z; };

	// TODO(Emily): Tag relevant packet types as client/server only.
	// TODO(Emily): Migrate direct MP11 lists to in-struct type tags w/
	//              reflection.
	// TODO(Emily): Add designated initializers to all packet struct init.
	// TODO(Emily): Since we have C++26 now (tentatively) we can eliminate a
	//              lot of the MP11 jank... in favour of C++26 reflection jank.

	enum class packet_type : std::uint16_t {
		null,
		terminate,

		begin_secure_session_request,
		begin_secure_session_response,
		begin_secure_session_stream,
		begin_secure_session_stream_response,

		authorize,
		authorize_guest,
		authorize_response,
		authorize_failure,

		client_message,
		broadcast_message,

		request_world_join,
		request_world_join_response,
		request_world_join_failure,
		request_world_asset,
		request_world_asset_response,
		leave_world,

		add_player_entity,
		update_entity_translation,

		max
	};
}

template<>
struct magic_enum::customize::enum_range<crawlspace::protocol::packet_type> {
	static constexpr int min = 0;
	static constexpr int max =
			enum_underlying(crawlspace::protocol::packet_type::max);
};

namespace crawlspace::protocol {
	struct [[gnu::packed]] freeform {
		freeform_extent length;
		/* char data[]; */
	};

	struct [[gnu::packed]] packet_header {
		packet_type type;
	};

	struct [[gnu::packed]] datagram_header {
		network_uuid uuid;
		std::uint64_t sequence;
		packet_header header;
		/* char data[]; */
		/* datagram_footer footer; */
	};

	struct [[gnu::packed]] datagram_footer {
		authorization_tag tag;
	};

	struct [[gnu::packed]] null {};

	struct [[gnu::packed]] terminate {};

	struct [[gnu::packed]] authorize {
		network_username username;
		freeform password;
	};

	struct [[gnu::packed]] authorize_guest {};

	struct [[gnu::packed]] authorize_response {
		network_uuid uuid;
	};

	enum class authorize_failure_reason : std::uint8_t {
		invalid_credentials,
		already_logged_in
	};

	struct [[gnu::packed]] authorize_failure {
		authorize_failure_reason reason;
	};

	struct [[gnu::packed]] client_message {
		freeform text;
	};

	struct [[gnu::packed]] broadcast_message {
		network_uuid uuid;
		freeform text;
	};

	struct [[gnu::packed]] request_world_join {
		freeform world_manifest_url;
	};

	struct [[gnu::packed]] request_world_join_response {
		blake3_hash world_manifest_hash;
		bool do_proxy;
		freeform proxy_base_url;
	};

	enum class world_join_failure_reason : std::uint8_t {
		no_world_file,
		unreachable,
		malformed,
		unsupported_scheme,
		internal_server_error
	};

	struct [[gnu::packed]] request_world_join_failure {
		world_join_failure_reason reason;
	};

	struct [[gnu::packed]] request_world_asset {
		freeform url;
	};

	struct [[gnu::packed]] request_world_asset_response {
		freeform proxied_url;
	};

	struct [[gnu::packed]] leave_world {};

	struct [[gnu::packed]] add_player_entity {
		network_entity entity;
		component::transform<network_vec3> transform;
		network_uuid uuid;
		freeform avatar_url;
	};

	struct [[gnu::packed]] update_entity_translation {
		network_entity entity;
		network_vec3 translation;
	};

	template<packet_type type>
	using packet_type_int =
			boost::mp11::mp_int<magic_enum::enum_underlying(type)>;

	template<packet_type type, typename data>
	using packet_pair = boost::mp11::mp_list<packet_type_int<type>, data>;

#define CRAWLSPACE_PACKET_TYPE(type) packet_pair<packet_type::type, type>
	using packet_types = boost::mp11::mp_list<
			CRAWLSPACE_PACKET_TYPE(begin_secure_session_request),
			CRAWLSPACE_PACKET_TYPE(begin_secure_session_response),
			CRAWLSPACE_PACKET_TYPE(begin_secure_session_stream),
			CRAWLSPACE_PACKET_TYPE(begin_secure_session_stream_response),

			CRAWLSPACE_PACKET_TYPE(authorize),
			CRAWLSPACE_PACKET_TYPE(authorize_guest),
			CRAWLSPACE_PACKET_TYPE(authorize_response),
			CRAWLSPACE_PACKET_TYPE(authorize_failure),

			CRAWLSPACE_PACKET_TYPE(null),
			CRAWLSPACE_PACKET_TYPE(terminate),

			CRAWLSPACE_PACKET_TYPE(client_message),
			CRAWLSPACE_PACKET_TYPE(broadcast_message),

			CRAWLSPACE_PACKET_TYPE(request_world_join),
			CRAWLSPACE_PACKET_TYPE(request_world_join_response),
			CRAWLSPACE_PACKET_TYPE(request_world_join_failure),
			CRAWLSPACE_PACKET_TYPE(request_world_asset),
			CRAWLSPACE_PACKET_TYPE(request_world_asset_response),
			CRAWLSPACE_PACKET_TYPE(leave_world),

			CRAWLSPACE_PACKET_TYPE(add_player_entity),
			CRAWLSPACE_PACKET_TYPE(update_entity_translation)>;
#undef CRAWLSPACE_PACKET_TYPE

	template<packet_type type>
	using data_from_type = boost::mp11::mp_second<boost::mp11::mp_map_find<
			packet_types,
			packet_type_int<type>>>;

	template<typename pair>
	using swap_pair = boost::mp11::mp_list<
			boost::mp11::mp_second<pair>,
			boost::mp11::mp_first<pair>>;

	using reverse_packet_types = boost::mp11::mp_transform<
			swap_pair,
			packet_types>;

	template<typename data>
	inline constexpr auto type_from_data = magic_enum::enum_cast<packet_type>(
			boost::mp11::mp_second<boost::mp11::mp_map_find<
					reverse_packet_types,
					data>>::value).value();

	using secure_handshake_packets = boost::mp11::mp_list<
			begin_secure_session_request,
			begin_secure_session_response,
			begin_secure_session_stream,
			begin_secure_session_stream_response>;

	using secure_packets = boost::mp11::mp_list<
			authorize,
			authorize_guest,
			authorize_response>;

	using datagram_packets = boost::mp11::mp_list<
			null,
			update_entity_translation>;

	using pre_authorize_packets = boost::mp11::mp_list<
			begin_secure_session_request,
			begin_secure_session_response,
			begin_secure_session_stream,
			begin_secure_session_stream_response,

			authorize,
			authorize_guest,
			authorize_response,
			authorize_failure,

			terminate>;

	using authorized_disallowed_packets = boost::mp11::mp_list<
			authorize,
			authorize_guest,
			authorize_response,
			authorize_failure>;

	using guest_disallowed_packets = boost::mp11::mp_list<
			client_message>;

	template<typename type>
	[[nodiscard]]
	consteval bool has_freeform() {
		bool found = false;
		boost::pfr::for_each_field(
				type{},
				[&found]<typename field_type>(const field_type&) {
					if constexpr(std::is_same_v<
							std::remove_cvref_t<field_type>,
							freeform>) {

						found = true;
					}
				});

		return found;
	}

	template<typename type>
	[[nodiscard]]
	const freeform& freeform_of(const type& packet) {
		const freeform* result = nullptr;
		boost::pfr::for_each_field(
				packet,
				[&result]<typename field_type>(const field_type& field) {
					if constexpr(std::is_same_v<
							std::remove_cvref_t<field_type>,
							freeform>) {

						result = &field;
					}
				});

		return *result;
	}

	[[nodiscard]]
	network_uuid to_network_uuid(const boost::uuids::uuid&);

	[[nodiscard]]
	boost::uuids::uuid from_network_uuid(const network_uuid&);

	[[nodiscard]]
	network_username to_network_username(std::string_view);
}

namespace crawlspace {
	[[nodiscard]]
	std::string_view string_from_freeform(std::span<const std::byte>);

	[[nodiscard]]
	std::span<const std::byte> freeform_from_string(std::string_view);
}
