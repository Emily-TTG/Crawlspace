#pragma once

namespace crawlspace {
	struct string_hash {
		using is_transparent = void;

		[[nodiscard]]
		std::size_t operator()(std::string_view key) const noexcept {
			return boost::hash<std::string_view>{}(key);
		}

		[[nodiscard]]
		std::size_t operator()(const std::string& key) const noexcept {
			return boost::hash<std::string_view>{}(key);
		}

		[[nodiscard]]
		std::size_t operator()(const char* key) const noexcept {
			return boost::hash<std::string_view>{}(key);
		}
	};

	template<typename value>
	using concurrent_flat_string_map = boost::unordered::concurrent_flat_map<
			std::string,
			value,
			string_hash,
			std::equal_to<>>;
}
