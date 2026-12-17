#include <crawlspace/common/async.inl>
#include <crawlspace/common/error.hpp>
#include <crawlspace/common/json.inl>
#include <crawlspace/common/manifest.hpp>
#include <crawlspace/common/protocol.hpp>

#include <boost/algorithm/hex.hpp>

namespace crawlspace {
	using hash_data = manifest_data::source_data::hash_data;
	using actor_source = manifest_data::actor::actor_source;
}

namespace simdjson {
	template<typename value_type>
	auto tag_invoke(
			deserialize_tag,
			value_type& in,
			crawlspace::hash_data& out) {

		std::string_view string{};
		if(auto error = in.get_string().get(string)) return error;

		const auto it = std::ranges::find(string, ':');
		const std::string_view data(it + 1, string.end());

		if(const std::string_view type(string.begin(), it); type == "none") {
			out.type = crawlspace::hash_data::hash_type::none;
			out.none = {};
		}
		else if(type == "blake3") {
			out.type = crawlspace::hash_data::hash_type::blake3;
			out.blake3 = {};

			boost::algorithm::unhex(
					data,
					reinterpret_cast<std::uint8_t*>(out.blake3.data()));
		}
		else {
			return INCORRECT_TYPE;
		}

		return SUCCESS;
	}

	template<typename value_type>
	auto tag_invoke(
			deserialize_tag,
			value_type& in,
			crawlspace::actor_source& out) {

		std::string_view string{};
		if(auto error = in.get_string().get(string)) return error;

		const auto it = std::ranges::find(string, ':');
		const std::string_view data(it + 1, string.end());

		if(const std::string_view type(string.begin(), it); type == "asset") {
			out.type = crawlspace::actor_source::source_type::asset;
			out.path = data;
		}
		else if(type == "surrogate") {
			out.type = crawlspace::actor_source::source_type::surrogate;
			out.path = data;
		}
		else {
			return INCORRECT_TYPE;
		}

		return SUCCESS;
	}
}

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
				if([[maybe_unused]] auto error = document.get(manifest)) {
					/*
					// TODO(Emily): Nicer general JSON error code conversion.
					// TODO(Emily): If the document parse completed (i.e. no
					//              current location) then a missing field or
					//              other logical operation has likely failed.
					if(const char* line{};
							!document.current_location().get(line)) {

						const char* end = json.data() + json.length();
						// TODO(Emily): Report to handler?
						const std::string_view snippet(
								// TODO(Emily): Scan backward for '\n' as well.
								line,
								std::find(line, end, '\n'));
					}
					*/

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
