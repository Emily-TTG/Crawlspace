#pragma once

#include <crawlspace/common/log.hpp>

struct ic_completion_env_s;

namespace boost::asio {
	class io_context;
}

namespace crawlspace::server {
	struct server_state;
	class server;

	class console {
		friend void isocline_word_completer(ic_completion_env_s*, const char*);

	private:
		using arguments = std::span<const std::string_view>;

		struct command_config {
			void(console::*handler)(arguments);
			bool confirm;
			std::optional<std::string_view> secure_argument;
		};

	private:
		static constexpr std::string_view failed_terminal_restore =
				"failed to restore terminal state; input may be unreliable";

	private:
		std::shared_ptr<spdlog::logger> logger;

		boost::asio::io_context& io_context;

		server& server;
		server_state& state;

		std::jthread thread;
		std::atomic<bool> last_processed;
		std::atomic<bool> should_quit;

	private:
		static void adapt_completer(ic_completion_env_s*, const char*);
		static void adapt_word_completer(ic_completion_env_s*, const char*);

	public:
		static void stop();

	public:
		console(
				boost::asio::io_context&,
				class server&,
				struct server_state&,
				const logger_config&);

		~console();

		console(const console&) = delete;
		console& operator=(const console&) noexcept = delete;

		console(console&&) noexcept = delete;
		console& operator=(console&&) noexcept = delete;

	public:
		[[nodiscard]]
		std::optional<char> get_unbuffered_char() const;

		[[nodiscard]]
		std::optional<std::string> get_secure_input() const;

		[[nodiscard]]
		bool prompt() const;

	public:
		void start();

	private:
		void read();
		void dispatch(std::string_view);

		void word_completer(ic_completion_env_s*, const char*) const;

		bool verify_arguments(
				std::initializer_list<std::string_view>,
				arguments) const;

	private:
		void quit(arguments);

		void register_user(arguments);
		void delete_user(arguments);

	private:
		static constexpr auto command_map = frozen::make_unordered_map<
				frozen::string,
				command_config>({

				{
						"quit",
						{
								.handler = &console::quit,
								.confirm = false,
								.secure_argument = std::nullopt
						}
				},
				{
						"register_user",
						{
								.handler = &console::register_user,
								.confirm = true,
								.secure_argument =
										"enter password (secure prompt)"
						}
				},
				{
						"delete_user",
						{
								.handler = &console::delete_user,
								.confirm = true,
								.secure_argument = std::nullopt
						}
				}
		});
	};
}
