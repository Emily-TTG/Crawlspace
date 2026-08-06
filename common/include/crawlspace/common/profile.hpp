#pragma once

#include <tracy/Tracy.hpp>

#ifndef CRAWLSPACE_PROFILE_ALLOCATION_CALLSTACK_DEPTH
# define CRAWLSPACE_PROFILE_ALLOCATION_CALLSTACK_DEPTH 0
#endif

#define CRAWLSPACE_PROFILE_DISCARD(...) ((void) sizeof((__VA_ARGS__, 0))) // NOLINT(*-sizeof-expression)

#ifdef CRAWLSPACE_PROFILING
# define CRAWLSPACE_PROFILE_ZONE ZoneScoped
# define CRAWLSPACE_PROFILE_ZONE_NAMED(name) ZoneScopedN(name)
# define CRAWLSPACE_PROFILE_ZONE_COLORED(color) ZoneScopedC(color)
# define CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(name, color) \
		ZoneScopedNC(name, color)

# define CRAWLSPACE_PROFILE_ZONE_VAR(variable, active) \
		ZoneNamed(variable, active)

# define CRAWLSPACE_PROFILE_ZONE_VAR_NAMED(variable, name, active) \
		ZoneNamedN(variable, name, active)

# define CRAWLSPACE_PROFILE_ZONE_VAR_COLORED(variable, color, active) \
		ZoneNamedC(variable, color, active)

# define CRAWLSPACE_PROFILE_ZONE_VAR_NAMED_COLORED( \
				variable, name, color, active) \
		ZoneNamedNC(variable, name, color, active)

# define CRAWLSPACE_PROFILE_ZONE_TRANSIENT(variable, active) \
		ZoneTransient(variable, active)

# define CRAWLSPACE_PROFILE_ZONE_TRANSIENT_NAMED(variable, name, active) \
		ZoneTransientN(variable, name, active)

# define CRAWLSPACE_PROFILE_ZONE_CALLSTACK \
		ZoneScopedS(CRAWLSPACE_PROFILE_ALLOCATION_CALLSTACK_DEPTH)

# define CRAWLSPACE_PROFILE_ZONE_CALLSTACK_NAMED(name) \
		ZoneScopedNS(name, CRAWLSPACE_PROFILE_ALLOCATION_CALLSTACK_DEPTH)

# define CRAWLSPACE_PROFILE_ZONE_TEXT(text, size) ZoneText(text, size)
# define CRAWLSPACE_PROFILE_ZONE_TEXT_FMT(...) ZoneTextF(__VA_ARGS__)
# define CRAWLSPACE_PROFILE_ZONE_NAME(name, size) ZoneName(name, size)
# define CRAWLSPACE_PROFILE_ZONE_NAME_FMT(...) ZoneNameF(__VA_ARGS__)
# define CRAWLSPACE_PROFILE_ZONE_VALUE(value) ZoneValue(value)
# define CRAWLSPACE_PROFILE_ZONE_COLOR(color) ZoneColor(color)
# define CRAWLSPACE_PROFILE_ZONE_ACTIVE ZoneIsActive

# define CRAWLSPACE_PROFILE_ZONE_TEXT_VAR(variable, text, size) \
		ZoneTextV(variable, text, size)

# define CRAWLSPACE_PROFILE_ZONE_NAME_VAR(variable, name, size) \
		ZoneNameV(variable, name, size)

# define CRAWLSPACE_PROFILE_ZONE_VALUE_VAR(variable, value) \
		ZoneValueV(variable, value)

# define CRAWLSPACE_PROFILE_ZONE_COLOR_VAR(variable, color) \
		ZoneColorV(variable, color)

# define CRAWLSPACE_PROFILE_ZONE_ACTIVE_VAR(variable) ZoneIsActiveV(variable)

# define CRAWLSPACE_PROFILE_FRAME FrameMark
# define CRAWLSPACE_PROFILE_FRAME_NAMED(name) FrameMarkNamed(name)
# define CRAWLSPACE_PROFILE_FRAME_BEGIN(name) FrameMarkStart(name)
# define CRAWLSPACE_PROFILE_FRAME_END(name) FrameMarkEnd(name)

# define CRAWLSPACE_PROFILE_PLOT(name, value) TracyPlot(name, value)
# define CRAWLSPACE_PROFILE_PLOT_CONFIG(name, format, step, fill, color) \
		TracyPlotConfig( \
				name, \
				crawlspace::profile::to_tracy(format), \
				step, \
				fill, \
				color)

# define CRAWLSPACE_PROFILE_MESSAGE(text, size) TracyMessage(text, size)
# define CRAWLSPACE_PROFILE_MESSAGE_LITERAL(text) TracyMessageL(text)

# define CRAWLSPACE_PROFILE_MESSAGE_COLORED(text, size, color) \
		TracyMessageC(text, size, color)

# define CRAWLSPACE_PROFILE_MESSAGE_LITERAL_COLORED(text, color) \
		TracyMessageLC(text, color)

# define CRAWLSPACE_PROFILE_APP_INFO(text, size) TracyAppInfo(text, size)
# define CRAWLSPACE_PROFILE_PROGRAM_NAME(name) TracySetProgramName(name)

# define CRAWLSPACE_PROFILE_LOCKABLE(type, name) TracyLockable(type, name)
# define CRAWLSPACE_PROFILE_LOCKABLE_NAMED(type, name, description) \
		TracyLockableN(type, name, description)

# define CRAWLSPACE_PROFILE_SHARED_LOCKABLE(type, name) \
		TracySharedLockable(type, name)

# define CRAWLSPACE_PROFILE_SHARED_LOCKABLE_NAMED(type, name, description) \
		TracySharedLockableN(type, name, description)

# define CRAWLSPACE_PROFILE_LOCKABLE_BASE(type) LockableBase(type)
# define CRAWLSPACE_PROFILE_SHARED_LOCKABLE_BASE(type) SharedLockableBase(type)
# define CRAWLSPACE_PROFILE_LOCK_MARK(name) LockMark(name)

# define CRAWLSPACE_PROFILE_LOCKABLE_NAME(name, text, size) \
		LockableName(name, text, size)

# define CRAWLSPACE_PROFILE_THREAD_NAME(name) tracy::SetThreadName(name)
# define CRAWLSPACE_PROFILE_THREAD_NAME_HINT(name, group) \
		tracy::SetThreadNameWithHint(name, group)

# define CRAWLSPACE_PROFILE_CONNECTED TracyIsConnected
# define CRAWLSPACE_PROFILE_STARTED TracyIsStarted
# define CRAWLSPACE_PROFILE_CONNECTION tracy::GetProfiler().ConnectionId()

# define CRAWLSPACE_PROFILE_FIBER_ENTER(name) TracyFiberEnter(name)
# define CRAWLSPACE_PROFILE_FIBER_ENTER_HINT(name, group) \
		TracyFiberEnterHint(name, group)

# define CRAWLSPACE_PROFILE_FIBER_LEAVE TracyFiberLeave

# define CRAWLSPACE_PROFILE_PARAMETER_REGISTER(callback, data) \
		TracyParameterRegister(callback, data)

# define CRAWLSPACE_PROFILE_PARAMETER_SETUP(index, name, boolean, value) \
		TracyParameterSetup(index, name, boolean, value)
#else
# define CRAWLSPACE_PROFILE_ZONE ((void) 0)
# define CRAWLSPACE_PROFILE_ZONE_NAMED(name) CRAWLSPACE_PROFILE_DISCARD(name)
# define CRAWLSPACE_PROFILE_ZONE_COLORED(color) CRAWLSPACE_PROFILE_DISCARD(color)
# define CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(name, color) \
		CRAWLSPACE_PROFILE_DISCARD(name, color)

# define CRAWLSPACE_PROFILE_ZONE_VAR(variable, active)
# define CRAWLSPACE_PROFILE_ZONE_VAR_NAMED(variable, name, active)
# define CRAWLSPACE_PROFILE_ZONE_VAR_COLORED(variable, color, active)
# define CRAWLSPACE_PROFILE_ZONE_VAR_NAMED_COLORED( \
		variable, name, color, active)

# define CRAWLSPACE_PROFILE_ZONE_TRANSIENT(variable, active)
# define CRAWLSPACE_PROFILE_ZONE_TRANSIENT_NAMED(variable, name, active)

# define CRAWLSPACE_PROFILE_ZONE_CALLSTACK ((void) 0)
# define CRAWLSPACE_PROFILE_ZONE_CALLSTACK_NAMED(name) \
		CRAWLSPACE_PROFILE_DISCARD(name)

# define CRAWLSPACE_PROFILE_ZONE_TEXT(text, size) \
		CRAWLSPACE_PROFILE_DISCARD(text, size)

# define CRAWLSPACE_PROFILE_ZONE_TEXT_FMT(...) \
		CRAWLSPACE_PROFILE_DISCARD(__VA_ARGS__)

# define CRAWLSPACE_PROFILE_ZONE_NAME(name, size) \
		CRAWLSPACE_PROFILE_DISCARD(name, size)

# define CRAWLSPACE_PROFILE_ZONE_NAME_FMT(...) \
		CRAWLSPACE_PROFILE_DISCARD(__VA_ARGS__)

# define CRAWLSPACE_PROFILE_ZONE_VALUE(value) CRAWLSPACE_PROFILE_DISCARD(value)
# define CRAWLSPACE_PROFILE_ZONE_COLOR(color) CRAWLSPACE_PROFILE_DISCARD(color)
# define CRAWLSPACE_PROFILE_ZONE_ACTIVE false

# define CRAWLSPACE_PROFILE_ZONE_TEXT_VAR(variable, text, size)
# define CRAWLSPACE_PROFILE_ZONE_NAME_VAR(variable, name, size)
# define CRAWLSPACE_PROFILE_ZONE_VALUE_VAR(variable, value)
# define CRAWLSPACE_PROFILE_ZONE_COLOR_VAR(variable, color)
# define CRAWLSPACE_PROFILE_ZONE_ACTIVE_VAR(variable) false

# define CRAWLSPACE_PROFILE_FRAME ((void) 0)
# define CRAWLSPACE_PROFILE_FRAME_NAMED(name) CRAWLSPACE_PROFILE_DISCARD(name)
# define CRAWLSPACE_PROFILE_FRAME_BEGIN(name) CRAWLSPACE_PROFILE_DISCARD(name)
# define CRAWLSPACE_PROFILE_FRAME_END(name) CRAWLSPACE_PROFILE_DISCARD(name)

# define CRAWLSPACE_PROFILE_PLOT(name, value) \
		CRAWLSPACE_PROFILE_DISCARD(name, value)

# define CRAWLSPACE_PROFILE_PLOT_CONFIG(name, format, step, fill, color) \
		CRAWLSPACE_PROFILE_DISCARD(name, format, step, fill, color)

# define CRAWLSPACE_PROFILE_MESSAGE(text, size) \
		CRAWLSPACE_PROFILE_DISCARD(text, size)

# define CRAWLSPACE_PROFILE_MESSAGE_LITERAL(text) \
		CRAWLSPACE_PROFILE_DISCARD(text)

# define CRAWLSPACE_PROFILE_MESSAGE_COLORED(text, size, color) \
		CRAWLSPACE_PROFILE_DISCARD(text, size, color)

# define CRAWLSPACE_PROFILE_MESSAGE_LITERAL_COLORED(text, color) \
		CRAWLSPACE_PROFILE_DISCARD(text, color)

# define CRAWLSPACE_PROFILE_APP_INFO(text, size) \
		CRAWLSPACE_PROFILE_DISCARD(text, size)

# define CRAWLSPACE_PROFILE_PROGRAM_NAME(name) CRAWLSPACE_PROFILE_DISCARD(name)

# define CRAWLSPACE_PROFILE_LOCKABLE(type, name) type name
# define CRAWLSPACE_PROFILE_LOCKABLE_NAMED(type, name, description) type name
# define CRAWLSPACE_PROFILE_SHARED_LOCKABLE(type, name) type name
# define CRAWLSPACE_PROFILE_SHARED_LOCKABLE_NAMED(type, name, description) \
		type name

# define CRAWLSPACE_PROFILE_LOCKABLE_BASE(type) type
# define CRAWLSPACE_PROFILE_SHARED_LOCKABLE_BASE(type) type
# define CRAWLSPACE_PROFILE_LOCK_MARK(name) ((void) name)

# define CRAWLSPACE_PROFILE_LOCKABLE_NAME(name, text, size) \
		CRAWLSPACE_PROFILE_DISCARD(text, size)

# define CRAWLSPACE_PROFILE_THREAD_NAME(name) CRAWLSPACE_PROFILE_DISCARD(name)
# define CRAWLSPACE_PROFILE_THREAD_NAME_HINT(name, group) \
		CRAWLSPACE_PROFILE_DISCARD(name, group)

# define CRAWLSPACE_PROFILE_CONNECTED false
# define CRAWLSPACE_PROFILE_STARTED false
# define CRAWLSPACE_PROFILE_CONNECTION std::uint64_t{ 0 }

# define CRAWLSPACE_PROFILE_FIBER_ENTER(name) CRAWLSPACE_PROFILE_DISCARD(name)
# define CRAWLSPACE_PROFILE_FIBER_ENTER_HINT(name, group) \
		CRAWLSPACE_PROFILE_DISCARD(name, group)

# define CRAWLSPACE_PROFILE_FIBER_LEAVE ((void) 0)

# define CRAWLSPACE_PROFILE_PARAMETER_REGISTER(callback, data) \
		CRAWLSPACE_PROFILE_DISCARD(callback, data)

# define CRAWLSPACE_PROFILE_PARAMETER_SETUP(index, name, boolean, value) \
		CRAWLSPACE_PROFILE_DISCARD(index, name, boolean, value)
#endif

#if defined(CRAWLSPACE_PROFILING) && defined(CRAWLSPACE_PROFILE_ALLOCATIONS)
# define CRAWLSPACE_PROFILE_ALLOC(address, size) TracyAlloc(address, size)
# define CRAWLSPACE_PROFILE_FREE(address) TracyFree(address)
# define CRAWLSPACE_PROFILE_ALLOC_POOL(address, size, pool) \
		TracyAllocN(address, size, pool)

# define CRAWLSPACE_PROFILE_FREE_POOL(address, pool) TracyFreeN(address, pool)

# define CRAWLSPACE_PROFILE_ALLOC_CALLSTACK(address, size) \
		TracyAllocS(address, size, CRAWLSPACE_PROFILE_ALLOCATION_CALLSTACK_DEPTH)

# define CRAWLSPACE_PROFILE_FREE_CALLSTACK(address) \
		TracyFreeS(address, CRAWLSPACE_PROFILE_ALLOCATION_CALLSTACK_DEPTH)

# define CRAWLSPACE_PROFILE_ALLOC_POOL_CALLSTACK(address, size, pool) \
		TracyAllocNS( \
				address, \
				size, \
				CRAWLSPACE_PROFILE_ALLOCATION_CALLSTACK_DEPTH, \
				pool)

# define CRAWLSPACE_PROFILE_FREE_POOL_CALLSTACK(address, pool) \
		TracyFreeNS(address, CRAWLSPACE_PROFILE_ALLOCATION_CALLSTACK_DEPTH, pool)

# define CRAWLSPACE_PROFILE_MEMORY_DISCARD(pool) TracyMemoryDiscard(pool)

# define CRAWLSPACE_PROFILE_SECURE_ALLOC(address, size) \
		TracySecureAlloc(address, size)

# define CRAWLSPACE_PROFILE_SECURE_FREE(address) TracySecureFree(address)
# define CRAWLSPACE_PROFILE_SECURE_ALLOC_POOL(address, size, pool) \
		TracySecureAllocN(address, size, pool)

# define CRAWLSPACE_PROFILE_SECURE_FREE_POOL(address, pool) \
		TracySecureFreeN(address, pool)
#else
# define CRAWLSPACE_PROFILE_ALLOC(address, size) \
		CRAWLSPACE_PROFILE_DISCARD(address, size)

# define CRAWLSPACE_PROFILE_FREE(address) CRAWLSPACE_PROFILE_DISCARD(address)
# define CRAWLSPACE_PROFILE_ALLOC_POOL(address, size, pool) \
		CRAWLSPACE_PROFILE_DISCARD(address, size, pool)

# define CRAWLSPACE_PROFILE_FREE_POOL(address, pool) \
		CRAWLSPACE_PROFILE_DISCARD(address, pool)

# define CRAWLSPACE_PROFILE_ALLOC_CALLSTACK(address, size) \
		CRAWLSPACE_PROFILE_DISCARD(address, size)

# define CRAWLSPACE_PROFILE_FREE_CALLSTACK(address) \
		CRAWLSPACE_PROFILE_DISCARD(address)

# define CRAWLSPACE_PROFILE_ALLOC_POOL_CALLSTACK(address, size, pool) \
		CRAWLSPACE_PROFILE_DISCARD(address, size, pool)

# define CRAWLSPACE_PROFILE_FREE_POOL_CALLSTACK(address, pool) \
		CRAWLSPACE_PROFILE_DISCARD(address, pool)

# define CRAWLSPACE_PROFILE_MEMORY_DISCARD(pool) \
		CRAWLSPACE_PROFILE_DISCARD(pool)

# define CRAWLSPACE_PROFILE_SECURE_ALLOC(address, size) \
		CRAWLSPACE_PROFILE_DISCARD(address, size)

# define CRAWLSPACE_PROFILE_SECURE_FREE(address) \
		CRAWLSPACE_PROFILE_DISCARD(address)

# define CRAWLSPACE_PROFILE_SECURE_ALLOC_POOL(address, size, pool) \
		CRAWLSPACE_PROFILE_DISCARD(address, size, pool)

# define CRAWLSPACE_PROFILE_SECURE_FREE_POOL(address, pool) \
		CRAWLSPACE_PROFILE_DISCARD(address, pool)
#endif

namespace crawlspace::profile {
	enum class plot_format {
		number,
		memory,
		percentage
	};

#ifdef TRACY_ENABLE
	[[nodiscard]]
	constexpr tracy::PlotFormatType to_tracy(const plot_format format) {
		switch(format) {
			case plot_format::memory: return tracy::PlotFormatType::Memory;
			case plot_format::percentage:
				return tracy::PlotFormatType::Percentage;

			default: return tracy::PlotFormatType::Number;
		}
	}
#endif

	namespace group {
		inline constexpr std::int32_t process = 0;
		inline constexpr std::int32_t io = 1;
		inline constexpr std::int32_t generic = 2;
		inline constexpr std::int32_t console = 3;
		inline constexpr std::int32_t session = 4;
		inline constexpr std::int32_t datagram = 5;
		inline constexpr std::int32_t database = 6;
		inline constexpr std::int32_t web = 7;
		inline constexpr std::int32_t world = 8;
	}

	void name_current_thread(const char*, std::int32_t = group::process);

	[[nodiscard]]
	std::string unique_fiber_name(std::string_view);

	void describe_program(const char*);

	void describe(std::string_view);

	namespace color {
		inline constexpr std::uint32_t net = 0x4A90D9;
		inline constexpr std::uint32_t crypto = 0x9B59B6;
		inline constexpr std::uint32_t session = 0x2ECC71;
		inline constexpr std::uint32_t database = 0xE67E22;
		inline constexpr std::uint32_t world = 0x16A085;
		inline constexpr std::uint32_t web = 0xF1C40F;
		inline constexpr std::uint32_t allocator = 0x7F8C8D;
		inline constexpr std::uint32_t error = 0xC0392B;
	}

	namespace pool {
		inline constexpr char coroutine[] = "coroutine";
		inline constexpr char packet[] = "packet";
		inline constexpr char world[] = "world";
		inline constexpr char ecs[] = "ecs";
		inline constexpr char database[] = "database";
		inline constexpr char general[] = "general";
	}

	namespace plot {
		inline constexpr char sessions[] = "sessions";
		inline constexpr char guest_sessions[] = "sessions (guest)";
		inline constexpr char worlds[] = "worlds";
		inline constexpr char web_connections[] = "web connections";

		inline constexpr char packets_read[] = "packets read";
		inline constexpr char packets_sent[] = "packets sent";
		inline constexpr char datagrams_read[] = "datagrams read";
		inline constexpr char datagrams_sent[] = "datagrams sent";

		inline constexpr char bytes_read[] = "bytes read";
		inline constexpr char bytes_sent[] = "bytes sent";
		inline constexpr char datagram_bytes_read[] = "datagram bytes read";
		inline constexpr char datagram_bytes_sent[] = "datagram bytes sent";

		inline constexpr char datagram_tag_failures[] = "datagram tag failures";
		inline constexpr char datagram_replays[] = "datagram replays";
		inline constexpr char datagram_malformed[] = "datagrams malformed";
		inline constexpr char packets_invalid[] = "packets invalid";
		inline constexpr char packets_rejected[] = "packets rejected";
		inline constexpr char authorize_failures[] = "authorize failures";

		inline constexpr char heap_committed[] = "heap committed";
		inline constexpr char heap_reserved[] = "heap reserved";
		inline constexpr char heap_peak[] = "heap peak";
	}

	class counter {
	private:
		const char* plot;
		std::atomic<std::int64_t> total;

	public:
		explicit counter(const char* plot) noexcept;
		~counter();

		counter(const counter&) = delete;
		counter& operator=(const counter&) noexcept = delete;

		counter(counter&&) noexcept = delete;
		counter& operator=(counter&&) noexcept = delete;

	public:
		void add(std::int64_t = 1);
		void remove(std::int64_t = 1);
	};

	namespace counters {
		inline counter sessions{ plot::sessions };
		inline counter guest_sessions{ plot::guest_sessions };
		inline counter worlds{ plot::worlds };
		inline counter web_connections{ plot::web_connections };

		inline counter packets_read{ plot::packets_read };
		inline counter packets_sent{ plot::packets_sent };
		inline counter datagrams_read{ plot::datagrams_read };
		inline counter datagrams_sent{ plot::datagrams_sent };

		inline counter bytes_read{ plot::bytes_read };
		inline counter bytes_sent{ plot::bytes_sent };
		inline counter datagram_bytes_read{ plot::datagram_bytes_read };
		inline counter datagram_bytes_sent{ plot::datagram_bytes_sent };

		inline counter datagram_tag_failures{ plot::datagram_tag_failures };
		inline counter datagram_replays{ plot::datagram_replays };
		inline counter datagram_malformed{ plot::datagram_malformed };
		inline counter packets_invalid{ plot::packets_invalid };
		inline counter packets_rejected{ plot::packets_rejected };
		inline counter authorize_failures{ plot::authorize_failures };
	}

	void configure_plots();
	void report_heap();

	namespace parameter {
		[[nodiscard]]
		bool datagram_zones() noexcept;

		[[nodiscard]]
		bool crypto_zones() noexcept;
	}

	void configure_parameters();
}
