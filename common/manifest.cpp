#include <crawlspace/common/async.inl>
#include <crawlspace/common/error.hpp>
#include <crawlspace/common/json.inl>
#include <crawlspace/common/manifest.hpp>
#include <crawlspace/common/protocol.hpp>

#include <boost/algorithm/hex.hpp>

#include "crawlspace/common/state.hpp"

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
		// The separator is optional as `none` carries no data.
		const std::string_view data = it == string.end() ?
				std::string_view{} :
				std::string_view(it + 1, string.end());

		if(const std::string_view type(string.begin(), it); type == "none") {
			out.type = crawlspace::hash_data::hash_type::none;
			out.none = {};
		}
		else if(type == "blake3") {
			// `unhex` does not bound its output.
			if(data.size() != out.blake3.size() * 2) return INCORRECT_TYPE;

			out.type = crawlspace::hash_data::hash_type::blake3;
			out.blake3 = {};

			// TODO(Emily): Use `sodium_hex2bin`.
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
		if(it == string.end()) return INCORRECT_TYPE;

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
	fu2::unique_function<collect_function> manifest_parser(
			tbb::task_arena& arena,
			fu2::unique_function<manifest_handler> handler) {

		return [&arena, handler = std::move(handler)](
				const std::span<const std::byte> data,
				const collect_result result) mutable ->
				awaitable_error {

			if(!result) {
				co_await handler(result.assume_error());
				co_return result.assume_error();
			}

			auto parse = [data] -> boost::outcome_v2::result<manifest_data> {
				const simdjson::padded_string json(string_from_freeform(data));

				// TODO(Emily): Should the parser be preserved.
				simdjson::ondemand::parser parser;
				auto it = parser.iterate(json);
				if(it.error()) {
					return application_error(
							application_error_code::malformed_json_document);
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

					return application_error(
							application_error_code::malformed_json_document);
				}

				return manifest;
			};

			auto parsed = co_await coroutine::dispatch_arena<
					boost::outcome_v2::result<manifest_data>>(
					arena,
					std::move(parse));

			const auto error = parsed ?
					application_error(application_error_code::success) :
					parsed.assume_error();

			co_await handler(std::move(parsed));
			co_return error;
		};
	}
}
