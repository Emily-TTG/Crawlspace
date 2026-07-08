#include <crawlspace/server/console.hpp>

#include <crawlspace/common/error.hpp>

#include <conio.h>
#include <windows.h>

namespace crawlspace::server {
	static std::string format_terminal_flags(const DWORD flags) {
		std::string out{};

		if(flags & ENABLE_PROCESSED_INPUT) out += "ENABLE_PROCESSED_INPUT";

#define CRAWLSPACE_FORMAT_FLAG(flag) if(flags & flag) out += " | " #flag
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

		return out.empty() ? "0" : out;
	}

	std::optional<char> console::get_unbuffered_char() {
		const int out = _getch();
		return out == EOF ? std::nullopt : std::optional<char>(out);
	}

	std::optional<std::string> console::get_secure_input() {
		std::string out{};

		const HANDLE handle = GetStdHandle(STD_INPUT_HANDLE);
		if(handle == INVALID_HANDLE_VALUE) {
			const auto result = platform_system_error(std::format(
					"GetStdHandle(STD_INPUT_HANDLE)"));

			SPDLOG_LOGGER_ERROR(logger, "{}", result.what());
			return std::nullopt;
		}

		DWORD original = 0;
		if(!GetConsoleMode(handle, &original)) {
			const auto result = platform_system_error(std::format(
					"GetConsoleMode({}, {})",
					handle,
					static_cast<void*>(&original)));

			SPDLOG_LOGGER_ERROR(logger, "{}", result.what());
			return std::nullopt;
		}

		const DWORD flags = original & ~ENABLE_ECHO_INPUT;
		if(!SetConsoleMode(handle, flags)) {
			const auto result = platform_system_error(std::format(
					"SetConsoleMode({}, {})",
					handle,
					format_terminal_flags(flags)));

			SPDLOG_LOGGER_ERROR(logger, "{}", result.what());
			return std::nullopt;
		}

		std::getline(std::cin, out);

		if(!SetConsoleMode(handle, original)) {
			const auto result = platform_system_error(std::format(
					"SetConsoleMode({}, {})",
					handle,
					format_terminal_flags(flags)));

			SPDLOG_LOGGER_ERROR(logger, "{}", result.what());
			SPDLOG_LOGGER_WARN(logger, failed_terminal_restore);
		}

		return out;
	}
}
