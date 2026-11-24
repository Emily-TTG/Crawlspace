#include <crawlspace/common/async.inl>
#include <crawlspace/common/error.hpp>
#include <crawlspace/common/manifest.hpp>
#include <crawlspace/common/protocol.hpp>

namespace crawlspace {
	manifest::manifest(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::thread_pool& asset_pool) :
			logger(logger),
			asset_pool(asset_pool) {}

	manifest::~manifest() = default;

	awaitable manifest::iterate() {
		for(auto it : document) {
			if(const auto error_code = it.error()) {
				SPDLOG_LOGGER_ERROR(
						logger,
						"failed to parse manifest leaf: {}",
						magic_enum::enum_name(error_code));

				co_return;
			}

			auto& value = it.value_unsafe();
			SPDLOG_LOGGER_INFO(
					logger,
					"{}",
					magic_enum::enum_name(
							value.type().value_unsafe()));
		}
	}

	awaitable_error manifest::parse_handler(
			const std::span<const std::byte> data,
			const boost::outcome_v2::result<bool> result) {

		if(!result || !result.assume_value()) {
			co_return application_error(
					application_error_code::operation_cancelled);
		}

		json = protocol::string_from_freeform(data);
		document = parser.iterate(json);

		coroutine::spawn_detached(
				asset_pool.get_executor(),
				std::bind(&manifest::iterate, this));

		co_return application_error(application_error_code::success);
	}
}
