#include <crawlspace/common/protocol.hpp>

#include <boost/uuid/uuid_io.hpp>

namespace crawlspace::protocol {
	network_uuid to_network_uuid(const boost::uuids::uuid& uuid) {
		const auto bytes = std::as_bytes(std::span(&uuid, 1));
		network_uuid result{};

		std::ranges::copy(bytes, result.begin());

		return result;
	}

	boost::uuids::uuid from_network_uuid(const network_uuid& uuid) {
		boost::uuids::uuid result{};
		auto bytes = std::as_writable_bytes(std::span(&result, 1));

		std::ranges::copy(uuid, bytes.begin());

		return result;
	}

	network_username to_network_username(const std::string_view username) {
		network_username result{};

		std::ranges::copy(username.begin(), username.end(), result.begin());

		return result;
	}
}

namespace crawlspace {
	std::string_view string_from_freeform(
			const std::span<const std::byte> freeform) {

		return {
			reinterpret_cast<const char*>(freeform.data()),
			freeform.size()
		};
	}

	std::span<const std::byte> freeform_from_string(
			const std::string_view string) {

		return {
			reinterpret_cast<const std::byte*>(string.data()),
			string.size()
		};
	}
}
