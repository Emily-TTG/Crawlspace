#include <crawlspace/common/error.hpp>

namespace crawlspace {
	int last_platform_error() noexcept {
		return errno;
	}

	boost::system::system_error platform_system_error(
			const int code,
			const std::string& context) {

		return generic_system_error(code, context);
	}

	boost::system::system_error platform_system_error(
			const std::string& context) {

		return generic_system_error(context);
	}
}
