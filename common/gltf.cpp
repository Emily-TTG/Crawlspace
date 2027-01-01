#include <crawlspace/common/error.hpp>
#include <crawlspace/common/formatter.inl>
#include <crawlspace/common/gltf.hpp>

#include <tiny_gltf_v3.h>

namespace crawlspace {
	gltf::gltf(const std::shared_ptr<spdlog::logger>& logger) :
			logger(logger) {}

	gltf::~gltf() = default;

	boost::outcome_v2::result<void> gltf::parse(
			// ReSharper disable once CppPassValueParameterByConstReference
			const boost::urls::url_view uri,
			const std::span<const std::byte> data,
			const bool binary) {

		constexpr tg3_parse_options options{
				.required_sections = TG3_NO_REQUIRE,
				.strictness = TG3_STRICT,
				// TODO(Emily): Apply world arena to glTF.
				.memory = {},

				.fs = {},
				.uri = {},
				.image = {},
				.stream = nullptr,
				.progress = nullptr,
				.progress_user_data = nullptr,

				.images_as_is = true,
				.preserve_image_channels = true,
				.store_original_json = false,
				.skip_extras_values = true,
				.borrow_input_buffers = true,
				.parse_float32 = false,
				.validate_indices = true,
				.validate_ranges = true,
				.max_external_file_size = 0
		};

		model = std::make_unique<tinygltf3::Model>();

		tinygltf3::ErrorStack error_stack{};

		const auto error = (binary ? tg3_parse_glb : tg3_parse)(
				model->get(),
				error_stack.get(),
				reinterpret_cast<const std::uint8_t*>(data.data()),
				data.size(),
				"",
				0,
				&options);

		if(error || error_stack.has_error()) {
			std::ostringstream stream{};
			for(std::size_t i = 0; i < error_stack.count(); ++i) {
				const auto& [
						severity,
						code,
						message,
						json_path,
						byte_offset ] = *error_stack.entry(i);

				stream <<
						"\n\t" << magic_enum::enum_name(severity) <<
						": @" << byte_offset <<
						" ('" << json_path << "') " <<
						magic_enum::enum_name(code) << " -- " <<
						message;
			}

			SPDLOG_LOGGER_ERROR(
					logger,
					"failed to parse '{}': {}{}",
					uri,
					magic_enum::enum_name(error),
					std::move(stream).str());

			return application_error(
					application_error_code::external_library_error);
		}

		return application_error(application_error_code::success);
	}

	tinygltf3::Model& gltf::get() const {
		return *model.get();
	}
}
