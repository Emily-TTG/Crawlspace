#pragma once

namespace crawlspace {
	class world {
	private:
		entt::registry registry;

	public:
		world();
		~world();

		world(const world&) = delete;
		world& operator=(const world&) noexcept = delete;

		world(world&&) noexcept = delete;
		world& operator=(world&&) noexcept = delete;
	};
}
