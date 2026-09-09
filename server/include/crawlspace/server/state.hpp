#pragma once

#include <crawlspace/server/config.hpp>
#include <crawlspace/server/providers.hpp>
#include <crawlspace/server/world.hpp>

#include <crawlspace/common/log.hpp>
#include <crawlspace/common/state.hpp>

#include <boost/uuid/uuid.hpp>
#include <boost/uuid/uuid_generators.hpp>

namespace crawlspace::server {
	class database;
	class server_session;

	using world_map = boost::unordered::pmr::concurrent_flat_map<
			boost::urls::url,
			std::shared_ptr<server_world>,
			url_hash,
			url_equal>;

	using session_map = boost::unordered::pmr::concurrent_flat_map<
			boost::uuids::uuid,
			std::shared_ptr<server_session>>;

	struct server_state {
		common_state common;

		logger_config logger_config;
		server_config config;

		std::unique_ptr<database> database;

		world_map worlds;
		session_map sessions;

		boost::uuids::random_generator uuid_generator;

		std::unique_ptr<world_location_provider> world_location;
	};
}
