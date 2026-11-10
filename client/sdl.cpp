#include <crawlspace/client/sdl.hpp>

#include <crawlspace/client/sdl/enum.hpp>

#include <SDL3/SDL_init.h>
#include <SDL3/SDL_messagebox.h>

namespace crawlspace::client {
	void telegraph_error(
			const std::shared_ptr<spdlog::logger>& logger,
			const std::string& message,
			const std::source_location& source_location) {

		logger->log({
				source_location.file_name(),
				static_cast<int>(source_location.line()),
				source_location.function_name()
		}, spdlog::level::critical, message);

		std::string copy = message;
		copy[0] = static_cast<char>(std::toupper(copy[0]));

		CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_ShowSimpleMessageBox(
						SDL_MESSAGEBOX_ERROR,
						"Fatal Error",
						copy.c_str(),
						nullptr));
	}

	bool create_sdl_environment(
			const std::shared_ptr<spdlog::logger>& logger) {

		CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetAppMetadataProperty(
						SDL_PROP_APP_METADATA_NAME_STRING,
						"Crawlspace"));

		CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetAppMetadataProperty(
						SDL_PROP_APP_METADATA_VERSION_STRING,
						CRAWLSPACE_VERSION_COMMIT));

		// TODO(Emily): Once we have a domain, put it here.
		CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetAppMetadataProperty(
						SDL_PROP_APP_METADATA_IDENTIFIER_STRING,
						"com.example.crawlspace"));

		CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetAppMetadataProperty(
						SDL_PROP_APP_METADATA_URL_STRING,
						"crawlspace.example.com"));

		CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetAppMetadataProperty(
						SDL_PROP_APP_METADATA_CREATOR_STRING,
						"Emily \"TTG\" Banerjee"));

		CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetAppMetadataProperty(
						SDL_PROP_APP_METADATA_COPYRIGHT_STRING,
						"Copyright (c) Emily \"TTG\" Banerjee"));

		CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_SetAppMetadataProperty(
						SDL_PROP_APP_METADATA_TYPE_STRING,
						"game"));

		if(!CRAWLSPACE_ERROR_LOG_SDL_BOOL(
				logger,
				SDL_InitSubSystem(SDL_INIT_VIDEO))) {

			telegraph_error(
					logger,
					std::format(
							"failed to initialize SDL: {}",
							SDL_GetError()));

			return false;
		}

		return true;
	}

	std::string_view event_name(const SDL_EventType type) {
		return magic_enum::enum_name(type);
	}

	std::string_view pixel_format_name(const SDL_PixelFormat format) {
		switch(format) {
			default: [[fallthrough]];
			case SDL_PIXELFORMAT_UNKNOWN: return "unknown";
			case SDL_PIXELFORMAT_INDEX1LSB: return "index1lsb";
			case SDL_PIXELFORMAT_INDEX1MSB: return "index1msb";
			case SDL_PIXELFORMAT_INDEX2LSB: return "index2lsb";
			case SDL_PIXELFORMAT_INDEX2MSB: return "index2msb";
			case SDL_PIXELFORMAT_INDEX4LSB: return "index4lsb";
			case SDL_PIXELFORMAT_INDEX4MSB: return "index4msb";
			case SDL_PIXELFORMAT_INDEX8: return "index8";
			case SDL_PIXELFORMAT_RGB332: return "rgb332";
			case SDL_PIXELFORMAT_XRGB4444: return "xrgb4444";
			case SDL_PIXELFORMAT_XBGR4444: return "xbgr4444";
			case SDL_PIXELFORMAT_XRGB1555: return "xrgb1555";
			case SDL_PIXELFORMAT_XBGR1555: return "xbgr1555";
			case SDL_PIXELFORMAT_ARGB4444: return "argb4444";
			case SDL_PIXELFORMAT_RGBA4444: return "rgba4444";
			case SDL_PIXELFORMAT_ABGR4444: return "abgr4444";
			case SDL_PIXELFORMAT_BGRA4444: return "bgra4444";
			case SDL_PIXELFORMAT_ARGB1555: return "argb1555";
			case SDL_PIXELFORMAT_RGBA5551: return "rgba5551";
			case SDL_PIXELFORMAT_ABGR1555: return "abgr1555";
			case SDL_PIXELFORMAT_BGRA5551: return "bgra5551";
			case SDL_PIXELFORMAT_RGB565: return "rgb565";
			case SDL_PIXELFORMAT_BGR565: return "bgr565";
			case SDL_PIXELFORMAT_RGB24: return "rgb24";
			case SDL_PIXELFORMAT_BGR24: return "bgr24";
			case SDL_PIXELFORMAT_XRGB8888: return "xrgb8888";
			case SDL_PIXELFORMAT_RGBX8888: return "rgbx8888";
			case SDL_PIXELFORMAT_XBGR8888: return "xbgr8888";
			case SDL_PIXELFORMAT_BGRX8888: return "bgrx8888";
			case SDL_PIXELFORMAT_ARGB8888: return "argb8888";
			case SDL_PIXELFORMAT_RGBA8888: return "rgba8888";
			case SDL_PIXELFORMAT_ABGR8888: return "abgr8888";
			case SDL_PIXELFORMAT_BGRA8888: return "bgra8888";
			case SDL_PIXELFORMAT_XRGB2101010: return "xrgb2101010";
			case SDL_PIXELFORMAT_XBGR2101010: return "xbgr2101010";
			case SDL_PIXELFORMAT_ARGB2101010: return "argb2101010";
			case SDL_PIXELFORMAT_ABGR2101010: return "abgr2101010";
			case SDL_PIXELFORMAT_RGB48: return "rgb48";
			case SDL_PIXELFORMAT_BGR48: return "bgr48";
			case SDL_PIXELFORMAT_RGBA64: return "rgba64";
			case SDL_PIXELFORMAT_ARGB64: return "argb64";
			case SDL_PIXELFORMAT_BGRA64: return "bgra64";
			case SDL_PIXELFORMAT_ABGR64: return "abgr64";
			case SDL_PIXELFORMAT_RGB48_FLOAT: return "rgb48_float";
			case SDL_PIXELFORMAT_BGR48_FLOAT: return "bgr48_float";
			case SDL_PIXELFORMAT_RGBA64_FLOAT: return "rgba64_float";
			case SDL_PIXELFORMAT_ARGB64_FLOAT: return "argb64_float";
			case SDL_PIXELFORMAT_BGRA64_FLOAT: return "bgra64_float";
			case SDL_PIXELFORMAT_ABGR64_FLOAT: return "abgr64_float";
			case SDL_PIXELFORMAT_RGB96_FLOAT: return "rgb96_float";
			case SDL_PIXELFORMAT_BGR96_FLOAT: return "bgr96_float";
			case SDL_PIXELFORMAT_RGBA128_FLOAT: return "rgba128_float";
			case SDL_PIXELFORMAT_ARGB128_FLOAT: return "argb128_float";
			case SDL_PIXELFORMAT_BGRA128_FLOAT: return "bgra128_float";
			case SDL_PIXELFORMAT_ABGR128_FLOAT: return "abgr128_float";
			case SDL_PIXELFORMAT_YV12: return "yv12";
			case SDL_PIXELFORMAT_IYUV: return "iyuv";
			case SDL_PIXELFORMAT_YUY2: return "yuy2";
			case SDL_PIXELFORMAT_UYVY: return "uyvy";
			case SDL_PIXELFORMAT_YVYU: return "yvyu";
			case SDL_PIXELFORMAT_NV12: return "nv12";
			case SDL_PIXELFORMAT_NV21: return "nv21";
			case SDL_PIXELFORMAT_P010: return "p010";
			case SDL_PIXELFORMAT_EXTERNAL_OES: return "external_oes";
			case SDL_PIXELFORMAT_MJPG: return "mjpg";
		}
	}
}
