#include <crawlspace/common/error.hpp>

namespace crawlspace {
	boost::system::system_error generic_system_error(
			const std::string& context) {

		return boost::system::system_error(
				errno,
				boost::system::generic_category(),
				context);
	}
}
