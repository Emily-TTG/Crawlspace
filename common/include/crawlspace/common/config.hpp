namespace crawlspace {
	struct common_config {
		bool allow_world_asset_from_local_peer;
		std::optional<std::filesystem::path> register_filesystem_data_source;
	};
}
