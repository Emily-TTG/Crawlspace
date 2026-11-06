#include <crawlspace/common/error.hpp>

#include <boost/system/detail/error_code.hpp>

#include <windows.h>

namespace crawlspace {
	int last_platform_error() noexcept {
		return static_cast<int>(GetLastError());
	}

	boost::system::error_code platform_system_error(const int code) {
		return {
				code,
				boost::system::system_category(),
		};
	}
}
