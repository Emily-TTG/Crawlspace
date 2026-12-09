#include <crawlspace/common/async.inl>
#include <crawlspace/common/error.hpp>
#include <crawlspace/common/filesystem.hpp>
#include <crawlspace/common/formatter.inl>

#include <boost/asio/bind_cancellation_slot.hpp>

namespace crawlspace {
	filesystem_filter::filesystem_filter(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::any_io_executor executor,
			llfio_v2::path_handle&& base) :
			data_filter(logger, std::move(executor)),
			base(std::move(base)) {}

	filesystem_filter::~filesystem_filter() = default;

	bool filesystem_filter::match(const boost::urls::url& url) {
		return url.scheme() == "file";
	}

	data_filter::read_result filesystem_filter::read(
			boost::urls::url&& url,
			fu2::unique_function<stream_handler> handler,
			const abnf2spirit::mime::parsed&,
			const read_info& info) {

		// NOTE(Emily): According to https://stackoverflow.com/a/15193744
		//              there isn't standard way to accept relative URIs so we
		//              need to do a minor transformation.
		const auto url_path = url.path();
		if(!url_path.starts_with('/')) {
			return application_error(
					application_error_code::malformed_url_path);
		}

		const auto path = std::filesystem::path(url_path.substr(1));

		// TODO(Emily): `read_strategy::whole` for `mapped_file_handle`.

		auto result = llfio_v2::file(
				base,
				llfio_v2::path_view(path),
				llfio_v2::handle::mode::read,
				llfio_v2::handle::creation::open_existing,
				llfio_v2::handle::caching::all,
				llfio_v2::handle::flag_base::maximum_prefetching);

		if(!result) {
			SPDLOG_LOGGER_ERROR(
					logger,
					"failed to open path '{}' for reading: {}",
					path,
					result.assume_error().message().c_str());

			return application_error(
					application_error_code::external_library_error);
		}

		const auto signal =
				std::make_shared<boost::asio::cancellation_signal>();

		// TODO(Emily): Use `BOOST_ASIO_HAS_FILE` if present. Still open with
		//              llfio then just hand off the fd.
		// TODO(Emily): Need to de-nest this a bit it's quite chunky.
		coroutine::spawn_detached(
				executor,
				boost::asio::bind_cancellation_slot(
						signal->slot(),
						[result = std::move(result),
								url = std::move(url),
								handler = std::move(handler),
								signal,
								info,
								path,
								this] mutable -> awaitable {

							(void) signal;

							auto& handle = result.assume_value();

							llfio_v2::statfs_t stats{};

							// TODO(Emily): Alignment is only used if the
							//              info struct requests a max size.
							auto filled = stats.fill(
									handle,
									llfio_v2::statfs_t::want::iosize |
											llfio_v2::statfs_t::want::bsize);

							if(!filled) {
								stats.f_iosize = ~UINT64_C(0);
								stats.f_bsize = ~UINT64_C(0);
							}

#ifdef __linux__
							// llfio maps `f_bsize` directly to its agnostic
							// struct, and Linux `f_bsize` is actually the
							// optimal transfer size, whilst `iosize` gets
							// filled by `f_frsize` which is the fragment size.
							// TODO(Emily): The per-file stat
							//              `stat_t::st_blksize` is currently
							//              too narrow and truncates. Fix then
							//              use the better value.
							std::uint64_t alignment = stats.f_iosize;
							std::uint64_t optimal = stats.f_bsize;
#else
							std::uint64_t alignment = stats.f_bsize;
							std::uint64_t optimal = stats.f_iosize;
#endif

							if(alignment == ~UINT64_C(0)) {
								alignment = llfio_v2::utils::page_size();
							}

							if(optimal == ~UINT64_C(0)) {
								optimal = 64 * alignment;
							}

							const auto aligned =
									info.chunk_ceiling / alignment * alignment;

							const bool use_optimal =
									info.chunk_ceiling == 0 ||
									info.chunk_ceiling > optimal;

							const auto size = use_optimal ? optimal : aligned;

							// TODO(Emily): Should definitely have an eye kept
							//              on it.
							std::vector<std::byte> chunk(size);

							std::uint64_t position =
									info.region ? (*info.region)[0] : 0;

							while(true) {
								// TODO(Emily): Multiple subsequent reads of 0
								//              should error out to avoid
								//              spinning reads over nothing.
								const auto read = llfio_v2::read(
										handle,
										position,
										{ { chunk.data(), chunk.size() } });

								// TODO(Emily): Report any non-cancellation
								//              errors coming out of the
								//              handler. Centralize for all
								//              filters.

								if(!read) {
									// TODO(Emily): Translate applicable error
									//              classes (or wholesale
									//              error categories for
									//              llfio?).
									SPDLOG_LOGGER_ERROR(
											logger,
											"read failed for '{}': {}",
											path,
											read.assume_error().message());
									(void) co_await handler({}, application_error(application_error_code::external_library_error));
									co_return;
								}

								position += read.assume_value();
								chunk.resize(read.assume_value());

								const bool end = read.assume_value() < size;
								const auto call = co_await handler(
										std::span(chunk),
										end);

								if(end || call == application_error(
										application_error_code::end_of_file)) {

									co_return;
								}

								// Vector will never shrink the internally
								// allocated buffer across a `clear()`.
								chunk.clear();
								chunk.resize(size);

								if(co_await coroutine::yield()) {
									(void) co_await handler({}, application_error(application_error_code::operation_cancelled));
									co_return;
								}
							}
						}));

		return read_handle(signal, executor);
	}
}
