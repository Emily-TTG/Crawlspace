#include <crawlspace/server/console.hpp>

// #include <crawlspace/common/syscall.hpp>
#include <crawlspace/common/error.hpp>

#include <iostream>

#include <termios.h>
#include <unistd.h>

namespace crawlspace::server {
	static std::optional<termios> get_termios(
			const std::shared_ptr<spdlog::logger>& logger) {

		termios io{};
		if(CRAWLSPACE_ERROR_LOG_PLATFORM(
				logger,
				::tcgetattr(STDIN_FILENO, &io), == -1)) {

			return std::nullopt;
		}

		return io;
	}

	static bool set_termios(
			const std::shared_ptr<spdlog::logger>& logger,
			const termios& io) {

		return !CRAWLSPACE_ERROR_LOG_PLATFORM(
				logger,
				::tcsetattr(STDIN_FILENO, TCSAFLUSH, &io), == -1);
	}

	std::optional<char> console::get_unbuffered_char() const {
		char out = '\0';

		const auto old = get_termios(logger);
		if(!old) return std::nullopt;

		termios io = old.value();
		io.c_lflag &= ~(ICANON | ECHO);
		io.c_cc[VMIN] = sizeof(out);
		io.c_cc[VTIME] = 0;

		if(!set_termios(logger, io)) return std::nullopt;

		CRAWLSPACE_ERROR_LOG_PLATFORM(
				logger,
				::read(STDIN_FILENO, &out, sizeof(out)),
				== -1);

		if(!set_termios(logger, old.value())) {
			SPDLOG_LOGGER_WARN(logger, failed_terminal_restore);
		}

		return out ? std::optional(out) : std::nullopt;
	}

	std::optional<std::string> console::get_secure_input() const {
		std::string out{};

		const auto old = get_termios(logger);
		if(!old) return std::nullopt;

		termios io = old.value();
		io.c_lflag &= ~ECHO;

		if(!set_termios(logger, io)) return std::nullopt;

		std::getline(std::cin, out);

		if(!set_termios(logger, old.value())) {
			SPDLOG_LOGGER_WARN(logger, failed_terminal_restore);
		}

		return out;
	}
}
