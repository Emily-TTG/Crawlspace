#pragma once

#include <crawlspace/common/world.hpp>

#include <boost/url/url.hpp>

namespace boost::asio {
	class thread_pool;
}

namespace crawlspace::server {
	class server_session;

	struct server_state;

	class server_world : public world {
		std::vector<std::shared_ptr<server_session>> clients;

		data_source server_data;

	public:
		server_world(
				const std::shared_ptr<spdlog::logger>&,
				boost::asio::thread_pool&,
				tbb::task_arena&,
				std::shared_ptr<entt::registry>&&,
				std::unique_ptr<asset_registry>&&);

		~server_world();

	public:
		server_world(const server_world&) = delete;
		server_world& operator=(const server_world&) noexcept = delete;

		server_world(server_world&&) noexcept = delete;
		server_world& operator=(server_world&&) noexcept = delete;

	public:
		void add_pending_client(const std::shared_ptr<server_session>&);
	};
}
