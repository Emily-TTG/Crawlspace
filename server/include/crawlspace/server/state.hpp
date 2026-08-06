#pragma once

#include <crawlspace/server/config.hpp>
#include <crawlspace/server/providers.hpp>
#include <crawlspace/server/world.hpp>

#include <crawlspace/common/log.hpp>
#include <crawlspace/common/url.hpp>

#include <crawlspace/net/web.hpp>

#include <boost/uuid/uuid.hpp>
#include <boost/uuid/uuid_generators.hpp>

#include <tbb/concurrent_vector.h>
#include <tbb/task_arena.h>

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

	using web_connection_map = boost::unordered::pmr::concurrent_flat_map<
			boost::urls::url,
			std::shared_ptr<web_connection>,
			url_hash,
			url_equal>;

	struct server_state {
		tbb::task_arena generic_pool;

		logger_config logger_config;
		config config;

		std::unique_ptr<database> database;

		world_map worlds;
		session_map sessions;

		boost::uuids::random_generator uuid_generator;

		std::unique_ptr<web_proxy_provider> web_proxy;
		std::unique_ptr<world_location_provider> world_location;

		web_connection_map web_connections;
	};
}
