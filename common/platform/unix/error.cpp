#include <crawlspace/common/error.hpp>

namespace crawlspace {
	int last_platform_error() noexcept {
		return last_generic_error();
	}

	boost::system::error_code platform_system_error(const int code) {
		return generic_system_error(code);
	}
}
