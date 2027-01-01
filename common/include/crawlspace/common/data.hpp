#pragma once

#include <crawlspace/common/async.hpp>
#include <crawlspace/common/secure.hpp>

#include <boost/asio/awaitable.hpp>

#include <boost/url/url.hpp>

namespace abnf2spirit::mime {
	struct parsed;
}


namespace crawlspace {
	using file_span = std::array<std::size_t, 2>;

	enum class read_strategy {
		// TODO(Emily): RFC 9218 Extensible Priorities.
		// Signal that data is consumed actively upon arrival rather than
		// collected.
		incremental,

		// Prefer chunk-based read strategies where available.
		chunked,

		// Prefer reading the whole source. May not always be honored.
		whole
	};

	struct read_info { // NOLINT(*-pro-type-member-init)
		// TODO(Emily): For HTTP/2 this can be `SETTINGS_MAX_FRAME_SIZE` and
		//              the flow-control window for HTTP/3.
		// TODO(Emily): RFC 9218 Add read urgency?
		// If the read is backed by a stream-like interface, dictates the
		// maximum read chunk that will be given.
		std::size_t chunk_ceiling;

		read_strategy strategy;

		// The sub-region of a file to read, if wanted.
		std::optional<file_span> region;
	};

	class read_handle {
	private:
		std::weak_ptr<boost::asio::cancellation_signal> signal;
		boost::asio::any_io_executor executor;

	public:
		read_handle();
		read_handle(
				std::weak_ptr<boost::asio::cancellation_signal>,
				boost::asio::any_io_executor);

		void cancel(
				boost::asio::cancellation_type =
						boost::asio::cancellation_type::terminal) const;
	};

	class data_filter {
		friend class data_source;

	public:
		using read_result = boost::outcome_v2::result<read_handle>;

	protected:
		std::shared_ptr<spdlog::logger> logger;

		boost::asio::any_io_executor executor;

	public:
		// Return the application error `end_of_file` to terminate the read.
		using stream_handler = awaitable_error(
				std::span<const std::byte>,
				boost::outcome_v2::result<bool>);

	public:
		data_filter(
				const std::shared_ptr<spdlog::logger>&,
				boost::asio::any_io_executor);

		virtual ~data_filter();

	public:
		data_filter(const data_filter&) = delete;
		data_filter& operator=(const data_filter&) noexcept = delete;

		data_filter(data_filter&&) noexcept;
		data_filter& operator=(data_filter&&) noexcept;

	protected:
		virtual bool match(const boost::urls::url&) = 0;

	public:
		virtual read_result read(
				boost::urls::url&&,
				fu2::unique_function<stream_handler>,
				const abnf2spirit::mime::parsed&,
				const read_info&) = 0;
	};

	class data_source {
	private:
		std::vector<std::unique_ptr<data_filter>> filters;

	public:
		data_source();
		~data_source();

	public:
		data_source(const data_source&) = delete;
		data_source& operator=(const data_source&) noexcept = delete;

		data_source(data_source&&) noexcept = delete;
		data_source& operator=(data_source&&) noexcept = delete;

	public:
		void register_filter(std::unique_ptr<data_filter>&&);

		data_filter::read_result read(
				boost::urls::url&&,
				fu2::unique_function<data_filter::stream_handler>,
				const abnf2spirit::mime::parsed&,
				const read_info&) const;
	};

	using collect_result = boost::outcome_v2::result<
			std::optional<protocol::blake3_hash>>;

	using collect_function = awaitable_error(
			std::span<const std::byte>,
			collect_result);

	using collect_hash = awaitable(const protocol::blake3_hash&);

	fu2::unique_function<data_filter::stream_handler> collect(
			fu2::unique_function<collect_function>,
			std::optional<fu2::unique_function<collect_hash>>&& =
					std::nullopt);
}
