#include <crawlspace/common/data.hpp>
#include <crawlspace/common/error.hpp>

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

	data_filter::read_result data_source::read(
			boost::urls::url&& url,
			fu2::unique_function<data_filter::stream_handler> handler,
			// TODO(Emily): MIME comparison not currently offered sans web
			//              backend.
			const abnf2spirit::mime::parsed& mime,
			const read_info& info) const {

		for(const auto& filter : filters) {
			if(!filter->match(url)) continue;

			return filter->read(
					std::move(url),
					std::move(handler),
					mime,
					info);
		}

		return application_error(application_error_code::no_matching_filter);
	}

	fu2::unique_function<data_filter::stream_handler> collect_handler(
			fu2::unique_function<data_filter::stream_handler> inner) {

		return [inner = std::move(inner),
				collect = std::make_unique<std::vector<std::byte>>()](
				const std::span<const std::byte> data,
				const boost::outcome_v2::result<bool> result) mutable ->
				awaitable_error {

			if(!result) co_return co_await inner(data, result);

			collect->insert_range(collect->end(), data);

			if(result.assume_value()) {
				co_return co_await inner(std::span(*collect), result);
			}

			co_return application_error(application_error_code::success);
		};
	}
}
