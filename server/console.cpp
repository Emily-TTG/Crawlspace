#include <crawlspace/server/console.hpp>
#include <crawlspace/server/database.hpp>
#include <crawlspace/server/state.hpp>
#include <crawlspace/server/server.hpp>

#include <crawlspace/common/async.inl>
#include <crawlspace/common/log.hpp>

#include <boost/asio/thread_pool.hpp>
#include <boost/asio/post.hpp>

#include <isocline.h>
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#include <isocline/src/completions.h>
#pragma clang diagnostic pop

namespace crawlspace::server {
	void console::adapt_completer(
			ic_completion_env_s* completion,
			const char* input) {

		ic_complete_word(completion, input, &adapt_word_completer, nullptr);
	}

	void console::adapt_word_completer(
			ic_completion_env_s* completion,
			const char* word) {

		// const auto self = static_cast<console*>(ic_completion_arg(completion));
		word_completer(completion, word);
	}

	void console::stop() {
		ic_async_stop();
	}

	console::console(
			boost::asio::thread_pool& io_pool,
			server_state& state,
			class server& server) :
			logger(std::make_shared<spdlog::logger>("console")),
			io_pool(io_pool),
			server(server),
			state(state) {

		apply_logger_defaults(logger, state.logger_config);

		last_processed.store(true, std::memory_order_release);
		should_quit.store(false, std::memory_order_release);
	}

	console::~console() {
		should_quit.store(true, std::memory_order_release);
		stop();
		if(thread.joinable()) thread.detach();
	}

	bool console::prompt() const {
		const auto result = get_unbuffered_char();
		return result && result.value() == 'Y';
	}

	void console::start() {
		thread = std::jthread(std::bind(&console::read, this));
	}

	void console::read() {
		profile::name_current_thread("console", profile::group::console);

		while(true) {
			while(!last_processed.load(std::memory_order_acquire)) {
				std::this_thread::yield();
			}

			if(should_quit.load(std::memory_order_acquire)) return;

			const char* line_raw = ic_readline_ex(
					"<@",
					adapt_completer,
					this,
					nullptr,
					nullptr);

			if(!line_raw) {
				boost::asio::post(
						io_pool,
						[this] {
							if(!should_quit.exchange(
									true,
									std::memory_order_acq_rel)) {

								server.shutdown();
							}
						});

				return;
			}

			std::string_view line(line_raw);

			last_processed.store(false, std::memory_order_release);
			boost::asio::post(io_pool, [this, line] {
				dispatch(line);
			});
		}
	}

	void console::dispatch(const std::string_view line) {
		CRAWLSPACE_PROFILE_ZONE_NAMED("console::dispatch");
		CRAWLSPACE_PROFILE_ZONE_TEXT(line.data(), line.size());

		auto command = line
				| std::views::split(' ')
				| std::views::transform(
						[](auto&& chunk) {
							return std::string_view(
									chunk.begin(),
									chunk.end());
						})
				| std::views::filter(
						[](const auto& string) {
							return !string.empty();
						})
				| std::ranges::to<std::vector>();

		if(command.empty()) goto done;

		if(const auto it = command_map.find(frozen::string(command.front()));
				it != command_map.end()) {

			const auto& [ handler, confirm, secure_argument ] = it->second;

			if(confirm) {
				SPDLOG_LOGGER_INFO(logger, "are you sure? (Y/n)");
				if(!prompt()) goto done;
			}

			if(secure_argument) {
				SPDLOG_LOGGER_INFO(logger, secure_argument.value());

				const auto result = get_secure_input();
				if(!result) goto done;

				command.emplace_back(result.value());
			}

			std::bind(handler, this, std::placeholders::_1)(
					std::span(command).subspan(1));
		}
		else if(!command.front().empty()) {
			SPDLOG_LOGGER_ERROR(logger, "invalid command '{}'", line);
		}

done:
		last_processed.store(true, std::memory_order_release);
	}

	void console::word_completer(
			ic_completion_env_s* completion,
			const char* word) {

		const long cursor = completion->cursor;
		const char* input = completion->input;

		const std::string_view prefix(input, static_cast<std::size_t>(cursor));
		const auto word_index = prefix.empty() ? 0 : std::ranges::count_if(
				std::views::iota(1u, prefix.size()),
				[&](const std::size_t i) {
					return prefix[i - 1] != ' ' && prefix[i] == ' ';
				});

		if(word_index == 0) {
			for(const auto& key : command_map | std::views::keys) {
				if(!std::string_view(key).starts_with(word)) continue;
				if(!ic_add_completion(completion, key.data())) return;
			}
		}
	}

	bool console::verify_arguments(
			const std::initializer_list<std::string_view> expected,
			const arguments arguments) const {

		if(arguments.size() != expected.size() - 1) {
			SPDLOG_LOGGER_ERROR(
					logger,
					"usage: {}",
					expected |
							std::views::join_with(' ') |
							std::ranges::to<std::string>());

			return false;
		}

		return true;
	}

	void console::quit(const arguments arguments) {
		if(!verify_arguments({ "quit" }, arguments)) return;

		should_quit.store(true, std::memory_order_release);
		server.shutdown();
	}

	// ReSharper disable once CppMemberFunctionMayBeConst
	void console::register_user(const arguments arguments) {
		if(!verify_arguments({
				"register_user",
				"<username>",
				// Password is prompted so we don't include it in the usage.
				"" },
				arguments)) {

			return;
		}

		coroutine::spawn_detached(
				io_pool,
				[&state = state,
						user_id = state.uuid_generator(),
						username = std::string(arguments[0]),
						password = std::string(arguments[1])]() -> awaitable {

					co_await state.database->register_user(
							user_id, username, password);
				});
	}

	// ReSharper disable once CppMemberFunctionMayBeConst
	void console::delete_user(const arguments arguments) {
		if(!verify_arguments({ "delete_user", "<username>" }, arguments)) {
			return;
		}

		coroutine::spawn_detached(
				io_pool,
				[this, username = std::string(arguments[0])]() -> awaitable {
					const auto lookup =
							co_await state.database->lookup_user_by_name(
									username);

					if(!lookup) {
						SPDLOG_LOGGER_ERROR(
								logger,
								"could not find user '{}'",
								username);

						co_return;
					}

					co_await state.database->delete_user(
							lookup.assume_value().user_id);
				});
	}
}
