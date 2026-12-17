#include <crawlspace/common/async.inl>
#include <crawlspace/common/error.hpp>
#include <crawlspace/common/manifest.hpp>
#include <crawlspace/common/protocol.hpp>

#include <boost/uuid/uuid_io.hpp>

namespace crawlspace {
	// TODO(Emily): World load time (CPU not network) should be capped.
	// TODO(Emily): Report malformed/mistyped JSON. Custom log sink to
	//              propagate specifically asset parse errors up to the user.
	fu2::unique_function<data_filter::stream_handler> manifest_parser(
			boost::asio::thread_pool& executor,
			fu2::unique_function<manifest_handler> handler) {

		return [&executor, handler = std::move(handler)](
				const std::span<const std::byte> data,
				boost::outcome_v2::result<bool> result) mutable ->
				awaitable_error {

			if(!result) {
				co_await handler(application_error(
						application_error_code::incomplete_read));

				co_return application_error(
						application_error_code::incomplete_read);
			}

			if(!result.assume_value()) {
				co_await handler(result.assume_error());
				co_return result.assume_error();
			}

			auto json = simdjson::padded_string(string_from_freeform(data));
			auto parse = [
					handler = std::move(handler),
					json = std::move(json)] mutable -> awaitable {

				// TODO(Emily): Should the parser be preserved.
				simdjson::ondemand::parser parser;
				auto it = parser.iterate(json);
				if(it.error()) {
					co_await handler(application_error(
							application_error_code::malformed_json_document));

					co_return;
				}

				simdjson::ondemand::document document =
						std::move(it.value_unsafe());

				manifest_data manifest{};
				if(document.get(manifest) != simdjson::error_code::SUCCESS) {
					// TODO(Emily): Nicer general JSON error code conversion.
					co_await handler(application_error(
							application_error_code::malformed_json_document));

					co_return;
				}

				co_await handler(std::move(manifest));
			};

			coroutine::spawn_detached(executor, std::move(parse));
			co_return application_error(application_error_code::success);
		};
	}
}
