#include <crawlspace/server/console.hpp>

#include <crawlspace/common/error.hpp>

#include <iostream>

#include <conio.h>
#include <windows.h>

namespace crawlspace::server {
	std::optional<char> console::get_unbuffered_char() const {
		const int out = _getch();
		return out == EOF ? std::nullopt : std::optional<char>(out);
	}

	std::optional<std::string> console::get_secure_input() const {
		std::string out{};

		const HANDLE handle = CRAWLSPACE_ERROR_LOG_PLATFORM(
				logger,
				::GetStdHandle(STD_INPUT_HANDLE), == INVALID_HANDLE_VALUE);

		if(handle == INVALID_HANDLE_VALUE) return std::nullopt;

		DWORD original = 0;
		if(!CRAWLSPACE_ERROR_LOG_PLATFORM(
				logger,
				::GetConsoleMode(handle, &original), == FALSE)) {

			return std::nullopt;
		}

		if(!CRAWLSPACE_ERROR_LOG_PLATFORM(
				logger,
				::SetConsoleMode(handle, original & ~ENABLE_ECHO_INPUT),
				== FALSE)) {

			return std::nullopt;
		}

		std::getline(std::cin, out);

		if(!CRAWLSPACE_ERROR_LOG_PLATFORM(
				logger,
				::SetConsoleMode(handle, original), == FALSE)) {

			SPDLOG_LOGGER_WARN(logger, failed_terminal_restore);
		}

		return out;
	}
}
