#pragma once

#include <crawlspace/common/log.hpp>

#include <boost/asio/awaitable.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/strand.hpp>

#include <boost/uuid/uuid.hpp>

namespace SQLite {
	class Database;
	class Statement;
	class Exception;
}

namespace crawlspace::server {
	struct server_state;

	class database {
	public:
		struct user_lookup {
			boost::uuids::uuid user_id;
			std::string password_hash;
		};

		enum class query_result {
			ok,
			error,
			not_found
		};

	private:
		std::shared_ptr<spdlog::logger> logger;

		server_state& state;

		boost::asio::strand<boost::asio::io_context::executor_type> strand;

		std::unique_ptr<SQLite::Database> sql;
		std::unique_ptr<SQLite::Statement> lookup_user_by_name_statement;
		std::unique_ptr<SQLite::Statement> register_user_statement;
		std::unique_ptr<SQLite::Statement> delete_user_statement;

	public:
		database(
				const std::filesystem::path&,
				server_state&,
				boost::asio::io_context&,
				const logger_config&);

		~database();

		database(const database&) = delete;
		database& operator=(const database&) noexcept = delete;

		database(database&&) noexcept = delete;
		database& operator=(database&&) noexcept = delete;

	private:
		query_result consume_sql_exception(
				std::string_view,
				const SQLite::Exception&,
				std::string_view = "failed to execute statement") const;

		[[nodiscard]]
		std::optional<boost::uuids::uuid> uuid_from_chars(const char*) const;

	public:
		boost::asio::awaitable<query_result> register_user(
				const boost::uuids::uuid&,
				const std::string&,
				const std::string&) const;

		boost::asio::awaitable<query_result> delete_user(
				const boost::uuids::uuid&) const;

		[[nodiscard]]
		boost::asio::awaitable<boost::outcome_v2::result<
				user_lookup,
				query_result>>

		lookup_user_by_name(const std::string&) const;
	};
}
