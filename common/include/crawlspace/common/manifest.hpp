#pragma once

#include <crawlspace/common/async.hpp>

#include <abnf2spirit/mime.hpp>

#include <boost/url/url.hpp>

#include <boost/uuid/uuid.hpp>

namespace crawlspace {
	struct manifest_data {
		struct {
			std::string name;
			std::string description;
			boost::uuids::uuid owner;

			struct {
				bool reject_incomplete_load;
			} config;
		} metadata;
		// TODO(Emily): Can we use a Boost bimap here?
		std::unordered_map<std::string, std::string> remap;

		struct source_data {
			enum class location_type {
				remote
			} location;
			abnf2spirit::mime::parsed format;
			boost::urls::url source;
			// TODO(Emily): (Tagged) union of hash types for consistency and to
			//              preserve the parse boundary.
			std::string hash;
			bool lazy;
		};
		std::unordered_map<std::string, source_data> sources;

		struct actor {
			enum class actor_kind {
				static_geometry
			} kind;
		};
		std::unordered_map<std::string, actor> scene;
	};

	class manifest {
	private:
		std::shared_ptr<spdlog::logger> logger;

		metadata metadata;

		// TODO(Emily): Review whether this should be a TBB arena instead that
		//              posts out to the truly-uncancellable work on upload
		//              threads etc.
		boost::asio::thread_pool& asset_pool;

		simdjson::ondemand::parser parser;
		simdjson::padded_string json;
		simdjson::ondemand::document document;

	public:
		manifest(
				const std::shared_ptr<spdlog::logger>&,
				boost::asio::thread_pool&);

		~manifest();

	public:
		manifest(const manifest&) = delete;
		manifest& operator=(const manifest&) noexcept = delete;

		manifest(manifest&&) = delete;
		manifest& operator=(manifest&&) noexcept = delete;

	private:
		awaitable iterate();

	public:
		awaitable_error parse_handler(
				std::span<const std::byte>,
				boost::outcome_v2::result<bool>);

		[[nodiscard]]
		const struct metadata& get_metadata() const noexcept;
	};
}
