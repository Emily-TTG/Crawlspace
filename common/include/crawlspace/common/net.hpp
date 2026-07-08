#pragma once

#include <boost/asio/awaitable.hpp>

namespace crawlspace {
	using awaitable = boost::asio::awaitable<void>;
}
