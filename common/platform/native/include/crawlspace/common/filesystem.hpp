#pragma once

#include <crawlspace/common/data.hpp>

namespace crawlspace {
	// TODO(Emily): Create pack/overlay filter.

	class filesystem_filter : public data_filter {
	private:
		llfio_v2::path_handle base;

	public:
		filesystem_filter(
				const std::shared_ptr<spdlog::logger>&,
				boost::asio::any_io_executor,
				llfio_v2::path_handle&&);

		~filesystem_filter() override;

	protected:
		bool match(const boost::urls::url&) override;

	public:
		read_result read(
				boost::urls::url&&,
				fu2::unique_function<stream_handler>,
				const abnf2spirit::mime::parsed&,
				const read_info&) override;
	};
}
