#include <crawlspace/server/console.hpp>

#include <crawlspace/common/error.hpp>

#include <termios.h>
#include <unistd.h>

namespace crawlspace::server {
	static boost::outcome_v2::result<
			termios,
			boost::system::system_error> get_termios() {

		termios io{};
		if(tcgetattr(STDIN_FILENO, &io) == -1) {
			return generic_system_error(std::format(
					"tcgetattr(STDIN_FILENO, {})",
					static_cast<void*>(&io)));
		}

		return io;
	}

	static boost::outcome_v2::result<
			void,
			boost::system::system_error> set_termios(

			const termios& io) {

		if(tcsetattr(STDIN_FILENO, TCSAFLUSH, &io) == -1) {
			return generic_system_error(std::format(
					"tcsetattr(STDIN_FILENO, TCSAFLUSH, {})",
					static_cast<const void*>(&io)));
		}

		return boost::outcome_v2::success();
	}

	std::optional<char> console::get_unbuffered_char() const {
		char out{};

		const auto old = get_termios();
		if(!old) {
			SPDLOG_LOGGER_ERROR(logger, "{}", old.error().what());
			return std::nullopt;
		}

		termios io = old.value();
		io.c_lflag &= ~(ICANON | ECHO);
		io.c_cc[VMIN] = sizeof(out);
		io.c_cc[VTIME] = 0;

		if(const auto result = set_termios(io); !result) {
			SPDLOG_LOGGER_ERROR(logger, "{}", result.assume_error().what());
			return std::nullopt;
		}

		if(::read(STDIN_FILENO, &out, sizeof(out)) != sizeof(out)) {
			const auto error = generic_system_error(
					std::format(
							"read(STDIN_FILENO, {}, {})",
							static_cast<void*>(&out),
							sizeof(out)));

			SPDLOG_LOGGER_ERROR(logger, "{}", error.what());
			out = '\0';
		}

		if(const auto result = set_termios(old.value()); !result) {
			SPDLOG_LOGGER_ERROR(logger, "{}", result.assume_error().what());
			SPDLOG_LOGGER_WARN(logger, failed_terminal_restore);
		}

		return out ? std::optional(out) : std::nullopt;
	}

	std::optional<std::string> console::get_secure_input() const {
		std::string out{};

		const auto old = get_termios();
		if(!old) {
			SPDLOG_LOGGER_ERROR(logger, "{}", old.error().what());
			return std::nullopt;
		}

		termios io = old.value();
		io.c_lflag &= ~ECHO;

		if(const auto result = set_termios(io); !result) {
			SPDLOG_LOGGER_ERROR(logger, "{}", result.assume_error().what());
			return std::nullopt;
		}

		std::getline(std::cin, out);

		if(const auto result = set_termios(old.value()); !result) {
			SPDLOG_LOGGER_ERROR(logger, "{}", result.assume_error().what());
			SPDLOG_LOGGER_WARN(logger, failed_terminal_restore);
		}

		return out;
	}
}
