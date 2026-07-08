#include <crawlspace/common/error.hpp>

namespace crawlspace {
	boost::system::system_error platform_system_error(
			const std::string& context) {

		return generic_system_error(context);
	}
}
