#pragma once

#include <crawlspace/common/async.hpp>

#include <boost/asio/awaitable.hpp>

#include <boost/uuid/uuid.hpp>

#include <filesystem>

namespace SQLite {
	class Database;
	class Statement;
	class Exception;
}

namespace crawlspace::server {
	struct server_state;

	class server_database {
	public:
		struct user_lookup {
			boost::uuids::uuid user_id;
			std::string password_hash;
		};

		// TODO(Emily): Having the limited scope has fallen out of code style
		//              move this off to the main error set.
		enum class query_result {
			ok,
			error,
			not_found
		};

	private:
		std::shared_ptr<spdlog::logger> logger;

		server_state& state;

		strand_type strand;

		std::unique_ptr<SQLite::Database> sql;
		std::unique_ptr<SQLite::Statement> lookup_user_by_name_statement;
		std::unique_ptr<SQLite::Statement> register_user_statement;
		std::unique_ptr<SQLite::Statement> delete_user_statement;

	public:
		server_database(
				boost::asio::thread_pool&,
				server_state&,
				const std::filesystem::path&);

		~server_database();

		server_database(const server_database&) = delete;
		server_database& operator=(const server_database&) noexcept = delete;

		server_database(server_database&&) noexcept = delete;
		server_database& operator=(server_database&&) noexcept = delete;

	private:
		query_result consume_sql_exception( // NOLINT(*-use-nodiscard)
				std::string_view,
				const SQLite::Exception&,
				std::string_view = "failed to execute statement") const;

		[[nodiscard]]
		std::optional<boost::uuids::uuid> uuid_from_chars(const char*) const;

	public:
		[[nodiscard]]
		boost::asio::awaitable<query_result> register_user(
				const boost::uuids::uuid&,
				const std::string&,
				const std::string&) const;

		[[nodiscard]]
		boost::asio::awaitable<query_result> delete_user(
				const boost::uuids::uuid&) const;

		[[nodiscard]]
		boost::asio::awaitable<boost::outcome_v2::result<
				user_lookup,
				query_result>>
				lookup_user_by_name(const std::string&) const;
	};
}
