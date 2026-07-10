#pragma once

#include <crawlspace/server/world.hpp>

#include <crawlspace/common/log.hpp>

#include <boost/uuid/uuid.hpp>
#include <boost/uuid/uuid_generators.hpp>

#include <tbb/task_arena.h>

namespace crawlspace::server {
	class database;
	class server_session;

	struct server_state {
		tbb::task_arena generic_pool;

		logger_config config;

		std::unique_ptr<database> database;

		boost::container::stable_vector<world> loaded_worlds;
		boost::unordered::concurrent_flat_map<boost::uuids::uuid, std::reference_wrapper<world>> client_worlds;

		boost::unordered::concurrent_flat_map<boost::uuids::uuid, std::reference_wrapper<server_session>> sessions;

		boost::uuids::random_generator uuid_generator;
	};
}
