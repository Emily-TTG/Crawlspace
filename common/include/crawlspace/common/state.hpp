#pragma once

#include <crawlspace/common/url.hpp>

#include <crawlspace/net/web.hpp>

#include <tbb/task_arena.h>

namespace crawlspace {
	// TODO(Emily): Add xxHash to all string hashes.
	//              Needs boost::hash_is_avalanching.
	using web_connection_map = boost::unordered::pmr::concurrent_flat_map<
			boost::urls::url,
			std::shared_ptr<web_connection>,
			url_hash,
			url_equal>;

	struct common_state {
		tbb::task_arena generic_pool;

		// TODO(Emily): When using a central proxy, this can collapse down to
		//              a single connection.
		web_connection_map web_connections;
	};
}
