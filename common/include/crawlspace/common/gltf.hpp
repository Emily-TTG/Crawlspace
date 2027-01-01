#pragma once

struct tg3_parse_options;
namespace tinygltf3 {
	class Model;
}

namespace crawlspace {
	class asset_registry;

	class gltf {
	private:
		std::shared_ptr<spdlog::logger> logger;

		std::unique_ptr<tinygltf3::Model> model;

	public:
		explicit gltf(const std::shared_ptr<spdlog::logger>&);
		~gltf();

	public:
		gltf(const gltf&) = delete;
		gltf& operator=(const gltf&) noexcept = delete;

		gltf(gltf&&) noexcept = delete;
		gltf& operator=(gltf&&) noexcept = delete;

	public:
		boost::outcome_v2::result<void> parse(
				boost::urls::url_view,
				std::span<const std::byte>,
				bool);

		tinygltf3::Model& get() const;
	};
}
