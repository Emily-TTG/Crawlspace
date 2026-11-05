#pragma once

namespace crawlspace {
	enum class application_error_code {
		success = 0,
		url_origin_mismatch,
		malformed_content_type
	};

	[[nodiscard]]
	boost::system::error_code application_error(application_error_code);

	[[nodiscard]]
	int last_platform_error() noexcept;

	[[nodiscard]]
	boost::system::system_error generic_system_error(int, const std::string&);

	[[nodiscard]]
	boost::system::system_error generic_system_error(const std::string&);

	[[nodiscard]]
	boost::system::system_error platform_system_error(int, const std::string&);

	[[nodiscard]]
	boost::system::system_error platform_system_error(const std::string&);
}

template<>
struct boost::system::is_error_code_enum<crawlspace::application_error_code> :
		std::true_type {};
