#include <crawlspace/common/error.hpp>

namespace crawlspace {
	class application_category final : public boost::system::error_category {
	public:
		constexpr application_category() noexcept :
				error_category(0x0AF7'6A26'A67A'1100ull) {}

		const char* name() const noexcept override {
			return "crawlspace";
		}

		std::string message(int ev) const override {
			switch(static_cast<application_error_code>(ev)) {
				case application_error_code::success: {
					return "success";
				}

				case application_error_code::url_origin_mismatch: {
					return "url origin mismatch";
				}
			}

			return "unknown error";
		}
	};

	constexpr application_category application_category_instance;

	boost::system::error_code application_error(
			const application_error_code code) {

		return boost::system::error_code(
				static_cast<int>(code),
				application_category_instance);
	}

	boost::system::system_error generic_system_error(
			const std::string& context) {

		return boost::system::system_error(
				errno,
				boost::system::generic_category(),
				context);
	}
}
