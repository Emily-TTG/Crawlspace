#include <crawlspace/common/async.inl>
#include <crawlspace/common/error.hpp>
#include <crawlspace/common/manifest.hpp>
#include <crawlspace/common/protocol.hpp>

#include <boost/uuid/uuid_io.hpp>

#include <boost/url/url.hpp>

#include <abnf2spirit/mime.hpp>

namespace {
	template<typename type>
	requires(!std::is_same_v<type, boost::uuids::uuid>)
	bool get(
			auto value,
			const std::string_view attribute,
			type& out,
			const type& other = {}) {

		auto inner = value[attribute];
		if(inner.error()) {
			out = other;
			return false;
		}

		if(inner.get(out)) {
			out = other;
			return false;
		}

		return true;
	}

	template<typename type>
	requires(!std::is_same_v<type, boost::uuids::uuid>)
	bool get(
			simdjson::simdjson_result<simdjson::ondemand::value> result,
			const std::string_view attribute,
			type& out,
			const type& other = {}) {

		return get(result.value_unsafe(), attribute, out, other);
	}

	template<std::size_t size>
	bool get(
			auto object,
			const std::string_view attribute,
			std::string& out,
			const char(&other)[size]) {

		return get(object, attribute, out, std::string(other));
	}

	bool get(
			auto object,
			const std::string_view attribute,
			boost::uuids::uuid& out,
			const boost::uuids::uuid& other = {}) {

		std::string view{};
		const bool success = get(
				object,
				attribute,
				view,
				boost::uuids::to_string(other));

		try {
			out = boost::uuids::uuid_from_string(view);
			return success;
		}
		catch(const boost::uuids::invalid_uuid&) {
			out = other;
			return false;
		}
	}

	bool get(
			auto object,
			const std::string_view attribute,
			boost::urls::url& out,
			const boost::urls::url& other = {}) {

		std::string_view view{};
		const bool success = get(
				object,
				attribute,
				view,
				std::string_view(other.buffer()));

		const auto result = boost::urls::parse_uri(view);
		if(!result) {
			out = other;
			return false;
		}

		out = result.unsafe_value();
		return success;
	}

	[[nodiscard]]
	bool get(
			auto object,
			const std::string_view attribute,
			abnf2spirit::mime::parsed& out) {

		std::string view{};
		const bool success = get(object, attribute, view);

		const auto result = abnf2spirit::mime::parse(view);
		if(!result) return false;

		out = result.value();
		return success;
	}
}

namespace crawlspace {
	manifest::manifest(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::thread_pool& asset_pool) :
			logger(logger),
			metadata{},
			asset_pool(asset_pool) {}

	manifest::~manifest() = default;

	// TODO(Emily): World load time (CPU not network) should be capped.
	// TODO(Emily): Report malformed/mistyped JSON. Write a schema to test
	//              against? Custom log sink to propagate specifically asset
	//              parse errors up to the user?
	// TODO(Emily): We're just parsing straight into structs for a lot of this
	//              so we could try out the simdjson reflection API.
	awaitable manifest::iterate() {
		if(auto object = document["metadata"]; !object.error()) {
			get(object, "name", metadata.name, "<unnamed>");
			get(object, "description", metadata.description);
			get(object, "owner", metadata.owner);

			if(const auto config = object.value_unsafe()["config"];
					!config.error()) {

				get(
						config,
						"reject-incomplete-load",
						metadata.config.reject_incomplete_load,
						false);
			}
		}

		if(auto sources = document["sources"]; !sources.error()) {
			for(auto it : sources) {
				if(it.error()) {
					const auto raw = sources.raw_json();
					SPDLOG_LOGGER_ERROR(
							logger,
							"malformed asset source list:\n{}",
							!raw.error() ? raw.value_unsafe() : "<unknown>");
				}

				if(auto object = it.get_object(); !object.error()) {
					bool invalid = false;
					struct {
						std::string name;
						abnf2spirit::mime::parsed format;
						boost::urls::url source;
					} source;

					if(!get(object, "name", source.name) ||
							source.name.empty()) {

						invalid = true;
						SPDLOG_LOGGER_ERROR(
								logger,
								"asset source missing 'name' attribute");
					}

					if(!get(object, "format", source.format)) {
						invalid = true;
						SPDLOG_LOGGER_ERROR(
								logger,
								"asset source '{}' missing or malformed "
								"'format' attribute",
								source.name);
					}

					if(!get(object, "source", source.source)) {
						invalid = true;
						SPDLOG_LOGGER_ERROR(
								logger,
								"asset source '{}' missing or malformed "
								"'source' attribute",
								source.name);
					}

					if(invalid) goto malformed_source;
				}
				else {
				malformed_source:;
					const auto raw = object.raw_json();
					SPDLOG_LOGGER_ERROR(
							logger,
							"malformed asset source:\n{}",
							!raw.error() ? raw.value_unsafe() : "<unknown>");
				}
			}
		}

		co_return;
	}

	awaitable_error manifest::parse_handler(
			const std::span<const std::byte> data,
			const boost::outcome_v2::result<bool> result) {

		if(!result || !result.assume_value()) {
			// TODO(Emily): How does this signal up to the world that it's
			//              now invalid?
			SPDLOG_LOGGER_ERROR(logger, "incomplete read for manifest");
			co_return application_error(
					application_error_code::operation_cancelled);
		}

		json = protocol::string_from_freeform(data);
		auto it = parser.iterate(json);
		if(it.error()) {
			co_return application_error(
					application_error_code::malformed_json_document);
		}

		document = std::move(it.value_unsafe());
		coroutine::spawn_detached(
				asset_pool.get_executor(),
				std::bind(&manifest::iterate, this));

		co_return application_error(application_error_code::success);
	}

	const metadata& manifest::get_metadata() const noexcept {
		return metadata;
	}
}
