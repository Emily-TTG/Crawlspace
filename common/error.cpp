#include <crawlspace/common/error.hpp>

#include <magic_enum/magic_enum_utility.hpp>

namespace crawlspace {
	constexpr std::size_t error_description_width = [] {
		std::size_t width = 0;

		for(const auto name :
				magic_enum::enum_names<application_error_code>()) {

			if(name.size() > width) width = name.size();
		}

		return width + 1;
	}();

	constexpr auto error_descriptions =
			magic_enum::enum_for_each<application_error_code>(
					[]<typename value>(const value) {
						constexpr auto name =
								magic_enum::enum_name<value::value>();

						std::array<char, error_description_width> buffer{};

						for(std::size_t i = 0; i < name.size(); ++i) {
							buffer[i] = name[i] == '_' ? ' ' : name[i];
						}

						return buffer;
					});

	static constexpr const char* error_enum_to_description(
			const int value) noexcept {

		const auto index = magic_enum::enum_index(
				static_cast<application_error_code>(value));

		return index ? error_descriptions[*index].data() : "unknown error";
	}

	// ReSharper disable once CppUseInternalLinkage
	class application_category final : public boost::system::error_category {
	public:
		constexpr application_category() noexcept :
				error_category(0x0AF7'6A26'A67A'1100ull) {}

		const char* name() const noexcept override {
			return "crawlspace";
		}

		std::string message(const int value) const override {
			return error_enum_to_description(value);
		}

		const char* message(
				const int value,
				char*,
				std::size_t) const noexcept override {

			return error_enum_to_description(value);
		}
	};

	constexpr application_category application_category_instance;

	boost::system::error_code application_error(
			const application_error_code code) {

		return {
				static_cast<int>(code),
				application_category_instance
		};
	}

	boost::system::system_error generic_system_error(
			const int code,
			const std::string& context) {

		return {
				code,
				boost::system::generic_category(),
				context
		};
	}

	boost::system::system_error generic_system_error(
			const std::string& context) {

		return generic_system_error(errno, context);
	}
}
