#include <crawlspace/server/console.hpp>
#include <crawlspace/server/database.hpp>
#include <crawlspace/server/server.hpp>

#include <crawlspace/common/async.inl>
#include <crawlspace/common/log.hpp>
#include <crawlspace/common/net.hpp>
#include <crawlspace/common/session.inl>

#include <boost/asio/thread_pool.hpp>

#include <boost/uuid/uuid.hpp>
#include <boost/uuid/uuid_io.hpp>

namespace crawlspace {
	template class session<
			server::server_session,
			net::native_reliable_transport>;
}

namespace crawlspace::server {
	server_session::server_session(
			const std::shared_ptr<spdlog::logger>& logger,
			boost::asio::thread_pool& io_pool,
			server_state& state,
			net::native_reliable_transport&& transport,
			datagram_listener& listener) :
			session(logger, io_pool, std::move(transport)),
			state(state),
			listener(listener) {

		notify_on_close = true;
	}

	server_session::~server_session() = default;

	awaitable server_session::write_datagram(
			const std::span<const std::byte> buffer) const {

		co_await listener.write(datagram_endpoint, buffer);
	}

	void server_session::consume_datagram(
			const std::span<const std::byte> raw,
			const boost::asio::ip::udp::endpoint& endpoint) {

		if(session::consume_datagram(raw)) datagram_endpoint = endpoint;
	}

	awaitable server_session::handle(
			const protocol::authorize& authorize,
			const std::span<const std::byte> password) {

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"session::authorize",
				profile::color::session);

		auto self = this->shared_from_this();

		const std::string_view raw(authorize.username);
		const std::string_view username(
				raw.begin(),
				std::ranges::find(raw, '\0'));

		CRAWLSPACE_PROFILE_ZONE_TEXT(username.data(), username.size());

		const auto lookup = co_await state.database->lookup_user_by_name(
				std::string(username));

		if(!lookup) {
			/*
			 * TODO(Emily): Slow pwhash only happens in the case that the
			 * lookup succeeds so a bad actor could do response-time probing
			 * for usernames.
			 * Add a dummy password hash that occurs in failure pathways to
			 * equalize timing.
			 */
			CRAWLSPACE_PROFILE_ZONE_COLOR(profile::color::error);
			profile::counters::authorize_failures.add();

			co_await send<protocol::authorize_failure>({
					protocol::authorize_failure_reason::invalid_credentials
			});
			co_await close();
			co_return;
		}

		const auto verify_result = co_await coroutine::dispatch_arena<int>(
				state.common.generic_pool,
				[&] {
					CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
							"crypto::pwhash verify",
							profile::color::crypto);

					return crypto_pwhash_str_verify(
							lookup.assume_value().password_hash.c_str(),
							reinterpret_cast<const char*>(password.data()),
							password.size());
				});

		if(verify_result == -1) {
			CRAWLSPACE_PROFILE_ZONE_COLOR(profile::color::error);
			profile::counters::authorize_failures.add();

			// TODO(Emily): Log security-critical failures to an audit log.
			// TODO(Emily): Rate limiting. Bump 'heat' per-packet-type, decay
			//              per-tick.
			SPDLOG_LOGGER_WARN(
					logger,
					"failed login attempt for user '{}'",
					uuid);

			co_await send<protocol::authorize_failure>({
					protocol::authorize_failure_reason::invalid_credentials
			});

			co_await close();
			co_return;
		}

		uuid = lookup.assume_value().user_id;

		if(!state.sessions.try_emplace(uuid, self)) {
			CRAWLSPACE_PROFILE_ZONE_COLOR(profile::color::error);
			profile::counters::authorize_failures.add();

			co_await send<protocol::authorize_failure>({
					protocol::authorize_failure_reason::already_logged_in
			});

			co_await close();
			co_return;
		}

		SPDLOG_LOGGER_INFO(
				logger,
				"authorized client '{}' as '{}' (username '{}')",
				reliable.get_remote_endpoint().address().to_string(),
				boost::uuids::to_string(uuid),
				username);

		co_await send<protocol::authorize_response>({
				protocol::to_network_uuid(uuid)
		});

		authorized = true;

		logger = std::make_shared<spdlog::logger>(std::format(
				"session({}{{{}}})",
				username,
				boost::uuids::to_string(uuid)));

		apply_logger_defaults(logger, state.logger_config);
	}

	// TODO(Emily): Handle some abuse deterrents for guest accounts with IP
	//              source limits for guest connections, maybe some
	//              proof-of-work?
	awaitable server_session::handle(const protocol::authorize_guest&) {
		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"session::authorize guest",
				profile::color::session);

		auto self = this->shared_from_this();

		uuid = state.uuid_generator();

		if(!state.sessions.try_emplace(uuid, self)) {
			CRAWLSPACE_PROFILE_ZONE_COLOR(profile::color::error);
			profile::counters::authorize_failures.add();

			co_await send<protocol::authorize_failure>({
					protocol::authorize_failure_reason::already_logged_in
			});

			co_await close();
			co_return;
		}

		profile::counters::guest_sessions.add();

		SPDLOG_LOGGER_INFO(
				logger,
				"authorized guest client '{}' as '{}'",
				reliable.get_remote_endpoint().address().to_string(),
				boost::uuids::to_string(uuid));

		co_await send<protocol::authorize_response>({
				protocol::to_network_uuid(uuid)
		});

		guest = true;
		authorized = true;

		logger = std::make_shared<spdlog::logger>(std::format(
				"session(\\[guest]{{{}}})",
				boost::uuids::to_string(uuid)));

		apply_logger_defaults(logger, state.logger_config);
	}

	// ReSharper disable once CppMemberFunctionMayBeConst
	awaitable server_session::handle(
			const protocol::client_message&,
			const std::span<const std::byte> text) {

		SPDLOG_LOGGER_INFO(logger, "{}", protocol::string_from_freeform(text));
		co_return;
	}

	awaitable server_session::handle(
			const protocol::request_world_join&,
			const std::span<const std::byte> url_data) {

		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"world::request join",
				profile::color::world);

		const auto url_string = protocol::string_from_freeform(url_data);
		CRAWLSPACE_PROFILE_ZONE_TEXT(url_string.data(), url_string.size());

		const boost::system::result<boost::urls::url> url =
				boost::urls::parse_uri(url_string);

		if(!url) {
			SPDLOG_LOGGER_ERROR(
					logger,
					"malformed world url '{}': {}",
					url_string,
					url.error().to_string());

			co_await send<protocol::request_world_join_failure>({
					protocol::world_join_failure_reason::malformed
			});

			co_return;
		}

		if(url->scheme_id() != boost::urls::scheme::http &&
				url->scheme_id() != boost::urls::scheme::https) {

			SPDLOG_LOGGER_ERROR(
					logger,
					"unsupported world url schema '{}'",
					url->scheme());

			co_await send<protocol::request_world_join_failure>({
					protocol::world_join_failure_reason::unsupported_scheme
			});

			co_return;
		}

		if(state.config.proxy_base) {
			// TODO(Emily): Implement content proxy.

			SPDLOG_LOGGER_ERROR(
					logger,
					"content proxy handling not yet implemented");

			co_await send<protocol::request_world_join_failure>({
					protocol::world_join_failure_reason::internal_server_error
			});

			co_return;
		}

		// TODO(Emily): This seems correct but may need de-dup if we accept
		//              an implicit index manifest.
		const auto world_key = normalize_connection_key(url.unsafe_value());

		const auto location = state.world_location->world_location(world_key);
		if(!location) {
			SPDLOG_LOGGER_ERROR(
					logger,
					"failed to locate live world instance for '{}': {}",
					url.unsafe_value().buffer(),
					location.assume_error().to_string());

			co_await send<protocol::request_world_join_failure>({
					protocol::world_join_failure_reason::internal_server_error
			});

			co_return;
		}

		if(location.assume_value()) {
			// TODO(Emily): Implement client redirect from central world
			//	            directory.

			SPDLOG_LOGGER_ERROR(
					logger,
					"world instance redirection not yet implemented");

			co_await send<protocol::request_world_join_failure>({
					protocol::world_join_failure_reason::internal_server_error
			});

			co_return;
		}
		// ReSharper disable once CppRedundantElseKeywordInsideCompoundStatement
		else {
			if(const auto result = state.world_location->post_location(world_key);
					!result) {

				SPDLOG_LOGGER_ERROR(
						logger,
						"failed to post ownership of world '{}': {}",
						world_key.buffer(),
						result.assume_error().to_string());

				// TODO(Emily): Get a more descriptive error here -- we may
				//              have raced with another server and just need to
				//              redirect the client.

				co_await send<protocol::request_world_join_failure>({
						protocol::world_join_failure_reason::internal_server_error
				});

				co_return;
			}
		}

		{
			CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
					"world::instance lookup",
					profile::color::world);

			state.worlds.try_emplace_and_visit(
					world_key,
					[&](auto& pair) {
						CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
								"world::instance create",
								profile::color::world);

						pair.second = server_world::create(
								state,
								reliable.get_executor(),
								url.unsafe_value());

						world = pair.second;
						profile::counters::worlds.add();
					},
					[&](auto& pair) {
						world = pair.second;
					});
		}

		world->add_pending_client(shared_from_this());

		stage = session_stage::joining_world;

		co_await send<protocol::request_world_join_response>(
				{
						.world_manifest_hash = world->get_world_manifest().hash,
						// TODO(Emily): This hardcoded to not proxy at the
						//              moment.
						.do_proxy = false,
						.proxy_base_url = {
								static_cast<protocol::freeform_extent>(
									url_data.size())
						}
				},
				url_data);
	}

	// ReSharper disable once CppMemberFunctionMayBeStatic
	awaitable server_session::handle(const protocol::null&) { // NOLINT(*-convert-member-functions-to-static)
		co_return;
	}

	server::server(
			boost::asio::thread_pool& io_pool,
			server_state& state,
			const boost::asio::ip::port_type port,
			const std::size_t datagram_concurrency) :
			server_logger(std::make_shared<spdlog::logger>("server")),
			session_logger(std::make_shared<spdlog::logger>("session")),
			io_pool(io_pool),
			state(state),
			acceptor(
					io_pool,
					boost::asio::ip::tcp::endpoint(
							boost::asio::ip::tcp::v4(),
							port)),
			listener(
					session_logger,
					io_pool,
					port,
					state,
					datagram_concurrency),
			// TODO(Emily): Redirect `SIGINT` to cancel current command.
			signal_set(io_pool, SIGINT, SIGTERM)
			// TODO(Emily): Some sort of `CRAWLSPACE_IF_PROFILING()`
			//              conditional macro for this.
#ifdef CRAWLSPACE_PROFILING
			, heap_timer(io_pool)
#endif
			{

		apply_logger_defaults(server_logger, state.logger_config);
		apply_logger_defaults(session_logger, state.logger_config);

		if(state.common.config.allow_world_asset_from_local_peer) {
			SPDLOG_LOGGER_WARN(
					server_logger,
					"loading assets from local peers is enabled");
		}

		signal_set.async_wait([&](
				const boost::system::error_code& error,
				int) {

			if(error) return;

			console::stop();
			shutdown();
		});
	}

	server::~server() = default;

	// TODO(Emily): Limit connections from a given IP.
	void server::accept() {
		acceptor.async_accept(
				[this](
						const boost::system::error_code& error,
						boost::asio::ip::tcp::socket socket) {

					if(error == boost::asio::error::operation_aborted) return;

					CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
							"server::accept",
							profile::color::session);

					if(error) {
						CRAWLSPACE_PROFILE_ZONE_COLOR(profile::color::error);
						SPDLOG_LOGGER_ERROR(
								server_logger,
								"failed connection: {}",
								error.message());
					}
					else {
						const auto session = std::make_shared<server_session>(
								session_logger,
								io_pool,
								state,
								net::native_reliable_transport(
										session_logger,
										io_pool,
										std::move(socket)),
								listener);

						sessions.push_back(session);

						coroutine::spawn_detached(
								session->get_strand(),
								session->listen());
					}

					accept();
				});
	}

	void server::listen() {
		listener.run();
		accept();
#ifdef CRAWLSPACE_PROFILING
		sample_heap();
#endif
	}

#ifdef CRAWLSPACE_PROFILING
	void server::sample_heap() {
		heap_timer.expires_after(std::chrono::seconds(1));
		heap_timer.async_wait([this](const boost::system::error_code& error) {
			if(error) return;

			profile::report_heap();
			sample_heap();
		});
	}
#endif

	void server::shutdown() {
		CRAWLSPACE_PROFILE_ZONE_NAMED_COLORED(
				"server::shutdown",
				profile::color::session);

		SPDLOG_LOGGER_INFO(server_logger, "shutting down...");

		if(boost::system::error_code error{}; acceptor.close(error)) {
			SPDLOG_LOGGER_ERROR(
					server_logger,
					"unable to gracefully close acceptor: {}",
					error.message());
		}

		listener.close();

		SPDLOG_LOGGER_INFO(
				server_logger,
				"terminating '{}' sessions...",
				sessions.size());

		for(const auto& session : sessions) {
			coroutine::spawn_detached(
					acceptor.get_executor(),
					session->close());
		}

		SPDLOG_LOGGER_INFO(server_logger, "done");

#ifdef CRAWLSPACE_PROFILING
		heap_timer.cancel();
#endif

		signal_set.cancel();
	}
}
