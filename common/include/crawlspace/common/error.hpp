#pragma once

namespace crawlspace {
	enum class application_error_code {
		success = 0,

		/// generic
		external_library_error,
		not_implemented,
		operation_cancelled,

		/// data
		end_of_file,
		// No data source filter accepted the URI, not necessarily that the
		// URI did not resolve.
		no_matching_filter,
		malformed_json_document,
		malformed_gltf_data,
		incomplete_read,

		// asset
		unhandled_mime_type,

		/// security
		content_path_out_of_scope,

		/// web
		url_origin_mismatch,
		malformed_content_type,
		malformed_url_path,

		/// client
		bad_display_mode,
		display_mapping_failed
	};

	[[nodiscard]]
	boost::system::error_code application_error(application_error_code);

	[[nodiscard]]
	int last_generic_error() noexcept;

	[[nodiscard]]
	boost::system::error_code generic_system_error(int = last_generic_error());

	[[nodiscard]]
	int last_platform_error() noexcept;

	[[nodiscard]]
	boost::system::error_code platform_system_error(int = last_platform_error());
}

#define CRAWLSPACE_ERROR_LOG_BASE(logger, call, context, condition, info) \
		[&] [[gnu::always_inline]] (const spdlog::source_loc& location) { \
			auto crawlspace_error_result = (call); \
			if(crawlspace_error_result condition) { \
				(logger)->log( \
						location, \
						spdlog::level::err, \
						"{}: {} ", \
						(context), \
						(info)); \
			} \
			\
			return crawlspace_error_result; \
		}({ \
				std::source_location::current().file_name(), \
				static_cast<int>(std::source_location::current().line()), \
				std::source_location::current().function_name() \
		})

#define CRAWLSPACE_ERROR_LOG_APPLICATION(logger, call, condition) \
		CRAWLSPACE_ERROR_LOG_BASE( \
				logger, \
				call, \
				#call, \
				condition, \
				application_error(crawlspace_error_result))

#define CRAWLSPACE_ERROR_LOG_GENERIC(logger, call, condition) \
		CRAWLSPACE_ERROR_LOG_BASE( \
				logger, \
				call, \
				#call, \
				condition, \
				generic_system_error())

#define CRAWLSPACE_ERROR_LOG_PLATFORM(logger, call, condition) \
		CRAWLSPACE_ERROR_LOG_BASE( \
				logger, \
				call, \
				#call, \
				condition, \
				platform_system_error())

template<>
struct boost::system::is_error_code_enum<crawlspace::application_error_code> :
		std::true_type {};

template<>
struct std::formatter<boost::system::error_code> {
	template<class context>
	// ReSharper disable once CppMemberFunctionMayBeStatic
	constexpr context::iterator parse(context& ctx) {
		return ctx.begin();
	}

	template<class context>
	// ReSharper disable once CppMemberFunctionMayBeStatic
	context::iterator format(
			const boost::system::error_code& code,
			context& ctx) const {

		std::ostringstream out{};
		out << code.message();

		return std::ranges::copy(std::move(out).str(), ctx.out()).out;
	}
};
