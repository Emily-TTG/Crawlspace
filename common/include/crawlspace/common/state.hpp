#pragma once

#include <boost/asio/thread_pool.hpp>

namespace crawlspace {
	struct state {
		boost::asio::thread_pool generic_pool;
	};
}
