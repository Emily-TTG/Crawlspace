#pragma once

#include <crawlspace/common/async.hpp>
#include <crawlspace/common/component.hpp>
#include <crawlspace/common/data.hpp>
#include <crawlspace/common/secure.hpp>

#include <abnf2spirit/mime.hpp>

#include <tbb/task_arena.h>

namespace crawlspace {
	struct manifest_data {
		struct {
			std::string name;
			std::string description{};

			[[=simdjson::default_value]]
			boost::uuids::uuid owner{};

			struct [[=simdjson::rename_all<simdjson::case_style::kebab_case>]] {
				[[=simdjson::default_value]]
				bool reject_incomplete_load{ false };
			} config;
		} metadata;

		[[=simdjson::default_value]]
		boost::unordered::unordered_flat_map<std::string, std::string> remap{};

		struct source_data {
			[[=simdjson::default_value]]
			enum class location_type {
				remote
			} location{ location_type::remote };

			[[=simdjson::default_value]]
			abnf2spirit::mime::parsed format{};

			boost::urls::url source;

			[[=simdjson::default_value]]
			struct hash_data {
				enum class hash_type {
					none,
					blake3
				} type{ hash_type::none };

				union {
					std::nullptr_t none{};
					protocol::blake3_hash blake3;
				};
			} hash{};

			[[=simdjson::default_value]]
			bool lazy{ true };
		};

		boost::unordered::unordered_flat_map<std::string, source_data> sources;

		struct actor {
			struct actor_source {
				enum class source_type {
					asset,
					surrogate
				} type;

				std::string path;
			} source;

			enum class [[=simdjson::rename_all<simdjson::case_style::kebab_case>]] actor_kind {
				compound,
				interactable,
				static_geometry
			} kind;

			[[=simdjson::default_value]]
			component::transform<glm::vec3> transform{};

			struct signal_data {
				std::string signal;
				std::string target;

				struct parameter {
					enum class parameter_type {
						string
					} type;

					std::string value;
				};

				std::vector<parameter> parameters;
			};

			[[=simdjson::default_value]]
			boost::unordered::unordered_flat_map<std::string, signal_data> signals{};
		};

		boost::unordered::unordered_flat_map<std::string, actor> scene;
	};

	using manifest_handler = awaitable(
			const boost::outcome_v2::result<manifest_data>&);

	fu2::unique_function<collect_function> manifest_parser(
			tbb::task_arena&,
			fu2::unique_function<manifest_handler>);
}
