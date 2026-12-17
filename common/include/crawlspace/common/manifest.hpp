#pragma once

#include <crawlspace/common/async.hpp>
#include <crawlspace/common/data.hpp>
#include <crawlspace/common/secure.hpp>

#include <abnf2spirit/mime.hpp>

#include <boost/bimap/bimap.hpp>

#include <boost/url/url.hpp>

#include <boost/uuid/uuid.hpp>

namespace crawlspace {
	struct manifest_data {
		struct {
			std::string name;
			std::string description;
			boost::uuids::uuid owner;

			[[=simdjson::rename_all<simdjson::case_style::kebab_case>]]
			struct {
				bool reject_incomplete_load;
			} config;
		} metadata;
	};

	struct manifest_data2 {
		struct {
			std::string name;
			std::string description;
			boost::uuids::uuid owner;

			[[=simdjson::rename_all<simdjson::case_style::kebab_case>]]
			struct {
				bool reject_incomplete_load;
			} config;
		} metadata;
		boost::bimaps::bimap<std::string, std::string> remap;

		struct source_data {
			enum class location_type {
				remote
			} location;

			abnf2spirit::mime::parsed format;
			boost::urls::url source;

			struct hash_data {
				enum class hash_type {
					blake3
				} type;

				union {
					protocol::blake3_hash blake3;
				};
			} hash;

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

	using manifest_handler = awaitable(
			const boost::outcome_v2::result<manifest_data>&);

	fu2::unique_function<data_filter::stream_handler> manifest_parser(
			boost::asio::thread_pool&,
			fu2::unique_function<manifest_handler>);
}
