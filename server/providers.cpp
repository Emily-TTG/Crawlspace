#include <crawlspace/server/providers.hpp>

namespace crawlspace::server {
	// TODO(Emily): Host-local providers should use
	//              `boost::asio::local::stream_protocol`.
	world_location_provider::~world_location_provider() = default;
}
