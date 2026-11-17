#include <crawlspace/common/async.inl>

namespace crawlspace {
	boost::asio::awaitable<bool> coroutine::yield() {
		co_await boost::asio::post(boost::asio::use_awaitable);

		const auto state = co_await boost::asio::this_coro::cancellation_state;
		co_return state.cancelled() != boost::asio::cancellation_type::none;
	}
}
