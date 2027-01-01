#pragma once

#include <crawlspace/common/config.hpp>
#include <crawlspace/common/data.hpp>
#include <crawlspace/common/url.hpp>
#include <crawlspace/common/web.hpp>

#include <tbb/task_arena.h>

#include <boost/uuid/uuid_generators.hpp>

namespace crawlspace {
	// TODO(Emily): Add xxHash to all string hashes.
	//              Needs boost::hash_is_avalanching.
	using web_connection_map = concurrent_flat_url_map<
			std::weak_ptr<web_connection>>;

	struct common_state {
		common_config config;

		tbb::task_arena generic_pool;
		tbb::task_arena asset_pool;

		boost::uuids::random_generator uuid_generator;

		// TODO(Emily): When using a central proxy, this can collapse down to
		//              a single connection.
		// TODO(Emily): In the long run it would be nice to query each server
		//              for HTTP/1|2|3 and multiplex/async as-possible on the
		//              line.
		// TODO(Emily): Who's responsible for sweeping dead connections?
		//              They're not expensive but we shouldn't just let them
		//              build up forever.
		// TODO(Emily): HTTP/1's lack of connection multiplexing means we
		//              should spawn multiple connections and use one-per-fetch
		//              depending on the read/network requirements and
		//              conditions.
		web_connection_map web_connections;
	};
}
