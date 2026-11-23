#pragma once

namespace crawlspace::client {
	struct client_config {
		std::optional<std::filesystem::path> register_filesystem_data_source;
	};
}
