#pragma once

#include <crawlspace/common/allocator.hpp>
#include <crawlspace/common/world.hpp>

#include <boost/url/url.hpp>

#include <boost/uuid/uuid.hpp>

namespace boost::asio {
	class thread_pool;
}

namespace crawlspace::server {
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

		std::pmr::vector<boost::uuids::uuid> pending_clients;

	public:
		[[nodiscard]]
		static std::shared_ptr<server_world> create(
				server_state&,
				boost::asio::thread_pool&,
				const boost::urls::url_view&);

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
		void add_pending_client(const boost::uuids::uuid&);
	};

	[[nodiscard]]
	boost::urls::url normalize_world_key(const boost::urls::url_view&);
}
