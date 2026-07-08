#include <crawlspace/common/error.hpp>

#include <windows.h>

namespace crawlspace {
	boost::system::system_error platform_system_error(
			const std::string& context) {

		return boost::system::system_error(
				GetLastError(),
				boost::system::system_category(),
				context);
	}
}
