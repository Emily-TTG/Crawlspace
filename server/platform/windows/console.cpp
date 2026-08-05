#include <crawlspace/server/console.hpp>

#include <crawlspace/common/syscall.hpp>

#include <conio.h>
#include <windows.h>

namespace crawlspace::server {
	// ReSharper disable once CppUseInternalLinkage
	struct terminal_flags {
		DWORD value;

		// ReSharper disable once CppNonExplicitConversionOperator
		constexpr operator DWORD() const noexcept {
			return value;
		}
	};

	namespace {
		constexpr auto invalid_handle = [](const HANDLE handle) {
			return handle == INVALID_HANDLE_VALUE;
		};

		constexpr auto returned_false = [](const BOOL result) {
			return !result;
		};
	}
}

template<>
struct crawlspace::describe_by_value<server::terminal_flags> :
		std::true_type {};

template<>
struct std::formatter<crawlspace::server::terminal_flags> :
		std::formatter<std::string_view> {

	auto format(
			const crawlspace::server::terminal_flags flags,
			std::format_context& context) const {

		std::string out{};

#define CRAWLSPACE_FORMAT_FLAG(flag) \
		if(flags.value & flag) { \
			if(!out.empty()) out += " | "; \
			out += #flag; \
		}

		CRAWLSPACE_FORMAT_FLAG(ENABLE_PROCESSED_INPUT);
		CRAWLSPACE_FORMAT_FLAG(ENABLE_LINE_INPUT);
		CRAWLSPACE_FORMAT_FLAG(ENABLE_ECHO_INPUT);
		CRAWLSPACE_FORMAT_FLAG(ENABLE_WINDOW_INPUT);
		CRAWLSPACE_FORMAT_FLAG(ENABLE_MOUSE_INPUT);
		CRAWLSPACE_FORMAT_FLAG(ENABLE_INSERT_MODE);
		CRAWLSPACE_FORMAT_FLAG(ENABLE_QUICK_EDIT_MODE);
		CRAWLSPACE_FORMAT_FLAG(ENABLE_EXTENDED_FLAGS);
		CRAWLSPACE_FORMAT_FLAG(ENABLE_AUTO_POSITION);
		CRAWLSPACE_FORMAT_FLAG(ENABLE_VIRTUAL_TERMINAL_INPUT);
		CRAWLSPACE_FORMAT_FLAG(ENABLE_PROCESSED_OUTPUT);
		CRAWLSPACE_FORMAT_FLAG(ENABLE_WRAP_AT_EOL_OUTPUT);
		CRAWLSPACE_FORMAT_FLAG(ENABLE_VIRTUAL_TERMINAL_PROCESSING);
		CRAWLSPACE_FORMAT_FLAG(DISABLE_NEWLINE_AUTO_RETURN);
		CRAWLSPACE_FORMAT_FLAG(ENABLE_LVB_GRID_WORLDWIDE);
#undef CRAWLSPACE_FORMAT_FLAG

		if(out.empty()) out = "0";

		return std::formatter<std::string_view>::format(out, context);
	}
};

namespace crawlspace::server {
	std::optional<char> console::get_unbuffered_char() const {
		const int out = _getch();
		return out == EOF ? std::nullopt : std::optional<char>(out);
	}

	std::optional<std::string> console::get_secure_input() const {
		std::string out{};

		const auto std_input = CRAWLSPACE_SYSCALL_IF_1(
				invalid_handle, GetStdHandle, STD_INPUT_HANDLE);

		if(!std_input) {
			SPDLOG_LOGGER_ERROR(logger, "{}", std_input.assume_error().what());
			return std::nullopt;
		}

		const HANDLE handle = std_input.value();

		DWORD original = 0;
		if(const auto result = CRAWLSPACE_SYSCALL_IF_2(
				returned_false, GetConsoleMode, handle, &original); !result) {

			SPDLOG_LOGGER_ERROR(logger, "{}", result.assume_error().what());
			return std::nullopt;
		}

		if(const auto result = CRAWLSPACE_SYSCALL_IF_2(
				returned_false,
				SetConsoleMode,
				handle,
				terminal_flags{original & ~ENABLE_ECHO_INPUT}); !result) {

			SPDLOG_LOGGER_ERROR(logger, "{}", result.assume_error().what());
			return std::nullopt;
		}

		std::getline(std::cin, out);

		if(const auto result = CRAWLSPACE_SYSCALL_IF_2(
				returned_false,
				SetConsoleMode,
				handle,
				terminal_flags{original}); !result) {

			SPDLOG_LOGGER_ERROR(logger, "{}", result.assume_error().what());
			SPDLOG_LOGGER_WARN(logger, failed_terminal_restore);
		}

		return out;
	}
}
