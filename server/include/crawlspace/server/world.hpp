#pragma once

#include <crawlspace/common/allocator.hpp>
#include <crawlspace/common/secure.hpp>
#include <crawlspace/common/world.hpp>

#include <boost/url/url.hpp>

#include <boost/uuid/uuid.hpp>

namespace boost::asio {
	class thread_pool;
}

namespace crawlspace::server {
	class server_session;

	struct server_state;

	class server_world : public world {
		enum class stage {
			loading,
			ready
		};

	private:
		std::shared_ptr<spdlog::logger> logger;

		[[maybe_unused]]
		server_state& state;

		[[maybe_unused]]
		stage stage;

		protocol::blake3_hash manifest_hash;

		std::pmr::vector<std::shared_ptr<server_session>> clients;

	public:
		[[nodiscard]]
		static std::shared_ptr<server_world> create(
				server_state&,
				boost::asio::thread_pool&,
				boost::urls::url_view);

	private:
		server_world(
				server_state&,
				boost::asio::thread_pool&,
				boost::urls::url_view,
				world_arena&);

	public:
		~server_world();

		server_world(const server_world&) = delete;
		server_world& operator=(const server_world&) noexcept = delete;

		server_world(server_world&&) noexcept = delete;
		server_world& operator=(server_world&&) noexcept = delete;

	public:
		void add_pending_client(const std::shared_ptr<server_session>&);

		[[nodiscard]]
		protocol::blake3_hash hash() const;
	};

	[[nodiscard]]
	boost::urls::url normalize_world_key(boost::urls::url_view);
}
