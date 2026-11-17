#include <crawlspace/common/data.hpp>

namespace crawlspace {
	read_handle::read_handle() = default;

	read_handle::read_handle(
			std::weak_ptr<boost::asio::cancellation_signal> signal,
			boost::asio::any_io_executor executor) :
			signal(std::move(signal)),
			executor(std::move(executor)) {}

	void read_handle::cancel(const boost::asio::cancellation_type type) const {
		if(auto owned = signal.lock()) {
			boost::asio::dispatch(
					executor,
					[owned = std::move(owned), type] {
						owned->emit(type);
					});
		}
	}

	data_filter::data_filter(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::any_io_executor executor) :
			logger(logger),
			executor(std::move(executor)) {}

	data_filter::~data_filter() = default;

	data_filter::data_filter(data_filter&&) noexcept = default;
	data_filter& data_filter::operator=(data_filter&&) noexcept = default;

	data_source::data_source() = default;
	data_source::~data_source() = default;

	void data_source::register_filter(std::unique_ptr<data_filter>&& filter) {
		filters.emplace_back(std::move(filter));
	}
}
