#include <crawlspace/common/error.hpp>

#include <windows.h>

namespace crawlspace {
	int last_platform_error() noexcept {
		return static_cast<int>(GetLastError());
	}

	boost::system::system_error platform_system_error(
			const int code,
			const std::string& context) {

		return boost::system::system_error(
				code,
				boost::system::system_category(),
				context);
	}

	boost::system::system_error platform_system_error(
			const std::string& context) {

		return platform_system_error(last_platform_error(), context);
	}
}
