#include <crawlspace/common/log.hpp>
#include <crawlspace/common/profile.hpp>
#include <crawlspace/common/version.hpp>

#include <mimalloc.h>

#include <sodium/version.h>

namespace crawlspace::profile {
	namespace {
		std::atomic datagram_zones_enabled{ true };
		std::atomic crypto_zones_enabled{ true };

#ifdef CRAWLSPACE_PROFILING
		enum class parameter_id : std::uint32_t {
			log_level,
			datagram_zones,
			crypto_zones
		};

		constexpr char log_level_parameter[] = "log level (0 trace, 6 off)";
		constexpr char datagram_zones_parameter[] = "datagram zones";
		constexpr char crypto_zones_parameter[] = "crypto zones";

		void on_parameter(
				void*,
				const std::uint32_t index,
				const std::int32_t value) {

			switch(static_cast<parameter_id>(index)) {
				case parameter_id::log_level: {
					const auto level = std::clamp<std::int32_t>(
							value,
							spdlog::level::trace,
							spdlog::level::off);

					set_global_log_level(
							static_cast<spdlog::level::level_enum>(level));

					break;
				}

				case parameter_id::datagram_zones:
					datagram_zones_enabled.store(
							value != 0,
							std::memory_order_relaxed);

					break;

				case parameter_id::crypto_zones:
					crypto_zones_enabled.store(
							value != 0,
							std::memory_order_relaxed);

					break;
			}
		}
#endif
	}

	namespace parameter {
		bool datagram_zones() noexcept {
			return datagram_zones_enabled.load(std::memory_order_relaxed);
		}

		bool crypto_zones() noexcept {
			return crypto_zones_enabled.load(std::memory_order_relaxed);
		}
	}

	void configure_parameters() {
#ifdef CRAWLSPACE_PROFILING
		CRAWLSPACE_PROFILE_PARAMETER_REGISTER(&on_parameter, nullptr);

		CRAWLSPACE_PROFILE_PARAMETER_SETUP(
				magic_enum::enum_underlying(parameter_id::log_level),
				log_level_parameter,
				false,
				spdlog::level::trace);

		CRAWLSPACE_PROFILE_PARAMETER_SETUP(
				magic_enum::enum_underlying(parameter_id::datagram_zones),
				datagram_zones_parameter,
				true,
				1);

		CRAWLSPACE_PROFILE_PARAMETER_SETUP(
				magic_enum::enum_underlying(parameter_id::crypto_zones),
				crypto_zones_parameter,
				true,
				1);
#endif
	}

	void name_current_thread(const char* name, const std::int32_t group) {
		thread_local bool named = false;
		if(named) return;

		named = true;
		CRAWLSPACE_PROFILE_THREAD_NAME_HINT(name, group);
	}

	void configure_plots() {
		const auto count = [](const char* name, const std::uint32_t color) {
			CRAWLSPACE_PROFILE_PLOT_CONFIG(
					name,
					plot_format::number,
					true,
					false,
					color);
		};

		const auto bytes = [](const char* name, const std::uint32_t color) {
			CRAWLSPACE_PROFILE_PLOT_CONFIG(
					name,
					plot_format::memory,
					false,
					true,
					color);
		};

		count(plot::sessions, color::session);
		count(plot::guest_sessions, color::session);
		count(plot::worlds, color::world);
		count(plot::web_connections, color::web);

		count(plot::packets_read, color::session);
		count(plot::packets_sent, color::session);
		count(plot::datagrams_read, color::net);
		count(plot::datagrams_sent, color::net);

		bytes(plot::bytes_read, color::session);
		bytes(plot::bytes_sent, color::session);
		bytes(plot::datagram_bytes_read, color::net);
		bytes(plot::datagram_bytes_sent, color::net);

		count(plot::datagram_tag_failures, color::error);
		count(plot::datagram_replays, color::error);
		count(plot::datagram_malformed, color::error);
		count(plot::packets_invalid, color::error);
		count(plot::packets_rejected, color::error);
		count(plot::authorize_failures, color::error);

		bytes(plot::heap_committed, color::allocator);
		bytes(plot::heap_reserved, color::allocator);
		bytes(plot::heap_peak, color::allocator);
	}

	void report_heap() {
		std::size_t current_rss{};
		std::size_t peak_rss{};
		std::size_t current_commit{};
		std::size_t peak_commit{};

		mi_process_info(
				nullptr,
				nullptr,
				nullptr,
				&current_rss,
				&peak_rss,
				&current_commit,
				&peak_commit,
				nullptr);

		CRAWLSPACE_PROFILE_PLOT(
				plot::heap_committed,
				static_cast<std::int64_t>(current_commit));

		CRAWLSPACE_PROFILE_PLOT(
				plot::heap_reserved,
				static_cast<std::int64_t>(current_rss));

		CRAWLSPACE_PROFILE_PLOT(
				plot::heap_peak,
				static_cast<std::int64_t>(peak_commit));
	}

	std::string unique_fiber_name(const std::string_view prefix) {
		static std::atomic<std::uint64_t> counter{ 0 };

		return std::format(
				"{} {}",
				prefix,
				counter.fetch_add(1, std::memory_order_relaxed));
	}

	void describe(const std::string_view text) {
		CRAWLSPACE_PROFILE_APP_INFO(text.data(), text.size());
	}

	counter::counter(const char* plot) noexcept :
			plot(plot),
			total(0) {}

	counter::~counter() = default;

	void counter::add(const std::int64_t amount) {
		CRAWLSPACE_PROFILE_PLOT(
				plot,
				total.fetch_add(amount, std::memory_order_relaxed) + amount);
	}

	void counter::remove(const std::int64_t amount) {
		add(-amount);
	}

	void describe_program(const char* name) {
		CRAWLSPACE_PROFILE_PROGRAM_NAME(name);
		name_current_thread("main", group::process);
		configure_plots();
		configure_parameters();

		describe(std::format("build: {}", version_commit));
		describe(std::format("configuration: {}", version_build_type));
		describe(std::format("compiler: {}", version_compiler));
		describe(std::format("libsodium: {}", sodium_version_string()));
		describe(std::format("username limit: {}", CRAWLSPACE_USERNAME_MAX));

		describe(std::format(
				"hardware concurrency: {}",
				std::thread::hardware_concurrency()));

#ifdef CRAWLSPACE_REUSEPORT_OPTION
		describe("datagram sockets: shared (reuse port)"sv);
#else
		describe("datagram sockets: exclusive"sv);
#endif
	}
}
