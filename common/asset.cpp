#include <crawlspace/common/asset.hpp>
#include <crawlspace/common/error.hpp>
#include <crawlspace/common/formatter.inl>

#include <abnf2spirit/mime.hpp>

#include "crawlspace/common/gltf.hpp"

namespace crawlspace {
	asset_registry::asset_registry(
			const std::shared_ptr<spdlog::logger>& logger,
			const std::shared_ptr<entt::registry>& scene) :
			logger(logger),
			scene(scene) {}

	asset_registry::~asset_registry() = default;

	asset_registry::asset_registry(asset_registry&&) noexcept = default;

	awaitable_error asset_registry::handle_gltf(
			const boost::urls::url uri,
			const bool binary,
			const std::span<const std::byte> data,
			const collect_result result) const {

		// TODO(Emily): Need a nice common mechanism,
		//              akin to `collect_handler`.
		if(!result) co_return result.assume_error();

		gltf model(logger);
		if(const auto parsed = model.parse(uri, data, binary); !parsed) {
			SPDLOG_LOGGER_ERROR(
					logger,
					"could not load '{}': {}",
					uri,
					parsed.assume_error());

			co_return application_error(
					application_error_code::malformed_gltf_data);
		}

		co_return application_error(application_error_code::success);
	}

	// TODO(Emily): Top level wrapper for adapting all errors out of handlers.
	asset_registry::handler_result asset_registry::get_handler(
			const boost::urls::url_view uri,
			const abnf2spirit::mime::parsed& mime) {

		// TODO(Emily): Scheme handlers should be part of an extensible system
		//              rather than this hardline system.
		if(mime.type == "model/gltf-binary") {
			return {
					collect(std::bind_front<&asset_registry::handle_gltf>(
							this,
							std::move(boost::urls::url(uri)),
							true)),
					// TODO(Emily): GLB front loads the JSON data so we could
					//              do progressive parsing.
					read_info{
							.chunk_ceiling = 0,
							.strategy = read_strategy::whole,
							.region = std::nullopt
					}
			};
		}

		SPDLOG_LOGGER_ERROR(logger, "unhandled MIME '{}'", mime);
		return application_error(application_error_code::unhandled_mime_type);
	}
}
