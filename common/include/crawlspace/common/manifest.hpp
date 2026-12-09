#pragma once

#include <crawlspace/common/async.hpp>

#include <boost/uuid/uuid.hpp>

namespace crawlspace {
	struct metadata {
		std::string name;
		std::string description;
		boost::uuids::uuid owner;

		struct {
			bool reject_incomplete_load;
		} config;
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
