#include <crawlspace/common/asset.hpp>
#include <crawlspace/common/error.hpp>
#include <crawlspace/common/formatter.inl>

#include <abnf2spirit/mime.hpp>

namespace crawlspace {
	asset_registry::asset_registry(
			const std::shared_ptr<spdlog::logger>& logger) : logger(logger) {}

	asset_registry::~asset_registry() = default;

	asset_registry::asset_registry(asset_registry&&) noexcept = default;
	asset_registry& asset_registry::operator=(
			asset_registry&&) noexcept = default;

	asset_registry::handler_result asset_registry::get_handler(
			const abnf2spirit::mime::parsed& mime) {

		SPDLOG_LOGGER_ERROR(logger, "unhandled MIME '{}'", mime);
		return application_error(application_error_code::unhandled_mime_type);
	}
}
