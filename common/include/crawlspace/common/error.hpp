#pragma once

namespace crawlspace {
	[[nodiscard]]
	boost::system::system_error generic_system_error(const std::string&);

	[[nodiscard]]
	boost::system::system_error platform_system_error(const std::string&);
}
