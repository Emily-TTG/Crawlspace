#include <crawlspace/server/database.hpp>
#include <crawlspace/server/schema.hpp>
#include <crawlspace/server/state.hpp>

#include <crawlspace/common/async.inl>
#include <crawlspace/common/secure.hpp>

#include <SQLiteCpp/Statement.h>
#include <SQLiteCpp/Database.h>

#include <sqlite3.h>

#include <boost/asio/dispatch.hpp>
#include <boost/asio/thread_pool.hpp>
#include <boost/asio/use_awaitable.hpp>

#include <boost/uuid/uuid_io.hpp>

// TODO(Emily): Database moves to a Postgres server in lieu of SQLite for
//              distributed -- keep an eye on
//              https://github.com/anarthal/nativepg.

namespace crawlspace::server {
	database::database(
			boost::asio::thread_pool& context,
			server_state& state,
			const std::filesystem::path& database_file) :
			logger(std::make_shared<spdlog::logger>("database")),
			state(state),
			strand(make_strand(
					context,
					"database",
					profile::group::database)) {

		apply_logger_defaults(logger, state.logger_config);

		try {
			sql = std::make_unique<SQLite::Database>(
					database_file,
					SQLite::OPEN_READWRITE |
							SQLite::OPEN_CREATE |
							SQLite::OPEN_NOMUTEX);
		}
		catch(const SQLite::Exception& exception) {
			(void) consume_sql_exception(
					database_file.string(),
					exception,
					"failed to open database");

			throw;
		}

		try {
			CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
					"db::apply schema",
					profile::color::database);

			sql->exec(std::string(sql_schema));
		}
		catch(const SQLite::Exception& exception) {
			(void) consume_sql_exception(
					CRAWLSPACE_SQL_SCHEMA,
					exception,
					"failed to execute database schema");

			throw;
		}

#define CRAWLSPACE_SQL_STATEMENT(id, query) \
		do { \
			try { \
				id = std::make_unique<SQLite::Statement>(*sql, query); \
			} \
			catch(const SQLite::Exception& exception) { \
				(void) consume_sql_exception(query, exception); \
				throw; \
			} \
		} while(0)

		CRAWLSPACE_SQL_STATEMENT(
				lookup_user_by_name_statement,
				"SELECT user_id, password_hash "
				"FROM users WHERE username = :username");

		CRAWLSPACE_SQL_STATEMENT(
				register_user_statement,
				"INSERT INTO users "
				"(user_id, username, password_hash)"
				"VALUES "
				"(:user_id, :username, :password_hash)");

		CRAWLSPACE_SQL_STATEMENT(
				delete_user_statement,
				"DELETE FROM users WHERE user_id=:user_id");
#undef CRAWLSPACE_SQL_STATEMENT
	}

	database::~database() = default;

	database::query_result database::consume_sql_exception(
			const std::string_view statement,
			const SQLite::Exception& exception,
			const std::string_view context) const {

		SPDLOG_LOGGER_ERROR(
				logger,
				"{} '{}': {}/{} '{}'",
				context,
				statement,
				exception.getErrorCode(),
				exception.getExtendedErrorCode(),
				exception.getErrorStr());

		return exception.getExtendedErrorCode() == SQLITE_CONSTRAINT_CHECK ?
				query_result::not_found :
				query_result::error;
	}

	std::optional<boost::uuids::uuid> database::uuid_from_chars(
			const char* uuid) const {

		boost::uuids::uuid result{};

		const std::string_view text(uuid);
		if(const auto error = boost::uuids::from_chars(
				text.begin(),
				text.end(),
				result); !error) {

			SPDLOG_LOGGER_ERROR(
					logger,
					"failed to convert uuid: {}",
					magic_enum::enum_name(error.ec));

			return std::nullopt;
		}

		return result;
	}

	boost::asio::awaitable<database::query_result> database::register_user(
			const boost::uuids::uuid& uuid,
			const std::string& username,
			const std::string& password) const {

		co_await boost::asio::dispatch(strand, boost::asio::use_awaitable);

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"db::register_user",
				profile::color::database);

		std::array<char, crypto_pwhash_STRBYTES> hashed{};

		const auto hash_result = co_await coroutine::dispatch_arena<int>(
				state.common.generic_pool,
				[&] {
					CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
							"crypto::pwhash",
							profile::color::crypto);

					return crypto_pwhash_str(
							hashed.data(),
							password.c_str(),
							password.size(),
							crypto_pwhash_OPSLIMIT_INTERACTIVE,
							crypto_pwhash_MEMLIMIT_INTERACTIVE);
				});

		if(hash_result == -1) {
			SPDLOG_LOGGER_ERROR(logger, "failed to generate password hash");
			co_return query_result::error;
		}

		try {
			register_user_statement->reset();
			register_user_statement->bind(
					":user_id",
					boost::uuids::to_string(uuid));

			register_user_statement->bindNoCopy(":username", username);
			register_user_statement->bindNoCopy(
					":password_hash",
					hashed.data());

			register_user_statement->exec();
		}
		catch(const SQLite::Exception& exception) {
			co_return consume_sql_exception(
					register_user_statement->getQuery(),
					exception);
		}

		SPDLOG_LOGGER_INFO(logger, "registered new user '{}'", username);

		co_return query_result::ok;
	}

	boost::asio::awaitable<database::query_result> database::delete_user(
			const boost::uuids::uuid& uuid) const {

		co_await boost::asio::dispatch(strand, boost::asio::use_awaitable);

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"db::delete_user",
				profile::color::database);

		try {
			delete_user_statement->reset();
			delete_user_statement->bind(
					":user_id",
					boost::uuids::to_string(uuid));

			delete_user_statement->exec();
		}
		catch(const SQLite::Exception& exception) {
			co_return consume_sql_exception(
					delete_user_statement->getQuery(),
					exception);
		}

		SPDLOG_LOGGER_INFO(
				logger,
				"deleted user '{}'",
				boost::uuids::to_string(uuid));

		co_return query_result::ok;
	}

	boost::asio::awaitable<boost::outcome_v2::result<
			database::user_lookup,
			database::query_result>> database::lookup_user_by_name(
			const std::string& name) const {

		co_await boost::asio::dispatch(strand, boost::asio::use_awaitable);

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"db::lookup_user_by_name",
				profile::color::database);

		CRAWLSPACE_PROFILE_ZONE_TEXT(name.data(), name.size());

		user_lookup result{};

		try {
			lookup_user_by_name_statement->reset();
			lookup_user_by_name_statement->bindNoCopy(":username", name);

			if(!lookup_user_by_name_statement->executeStep()) {
				co_return query_result::error;
			}

			const SQLite::Column user_id =
					lookup_user_by_name_statement->getColumn(0);

			if(!user_id.isText()) {
				SPDLOG_LOGGER_ERROR(logger, "got wrong type for `user_id`");
				co_return query_result::error;
			}

			const auto convert_result = uuid_from_chars(user_id.getText());
			if(!convert_result) co_return query_result::error;

			result.user_id = convert_result.value();

			const SQLite::Column password_hash =
					lookup_user_by_name_statement->getColumn(1);

			if(!password_hash.isText()) {
				SPDLOG_LOGGER_ERROR(
						logger,
						"got wrong type for `password_hash`");

				co_return query_result::error;
			}

			result.password_hash = std::string(password_hash.getText());
		}
		catch(const SQLite::Exception& exception) {
			co_return consume_sql_exception(
					lookup_user_by_name_statement->getQuery(),
					exception);
		}

		co_return result;
	}
}
