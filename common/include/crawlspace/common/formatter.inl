#pragma once

#include <abnf2spirit/mime.hpp>

namespace crawlspace {
	template<typename type>
	struct url_formatter {
		template<class context>
		// ReSharper disable once CppMemberFunctionMayBeStatic
		constexpr context::iterator parse(context& ctx) {
			return ctx.begin();
		}

		template<class context>
		// ReSharper disable once CppMemberFunctionMayBeStatic
		context::iterator format(const type& url, context& ctx) const {
			std::ostringstream out{};
			out << url.data();

			return std::ranges::copy(std::move(out).str(), ctx.out()).out;
		}
	};
}

template<>
struct std::formatter<boost::urls::url_view, char> : crawlspace::url_formatter<boost::urls::url_view> {
	using url_formatter::parse;
	using url_formatter::format;
};

template<>
struct std::formatter<boost::urls::url, char> : crawlspace::url_formatter<boost::urls::url> {
	using url_formatter::parse;
	using url_formatter::format;
};

template<>
struct std::formatter<llfio_v2::file_io_error, char> {
	template<class context>
	// ReSharper disable once CppMemberFunctionMayBeStatic
	constexpr context::iterator parse(context& ctx) {
		return ctx.begin();
	}

	template<class context>
	// ReSharper disable once CppMemberFunctionMayBeStatic
	context::iterator format(
			const llfio_v2::file_io_error& error,
			context& ctx) const {

		const auto& message = error.message();

		std::ostringstream out{};
		out << std::string_view(message.begin(), message.end());

		return std::ranges::copy(std::move(out).str(), ctx.out()).out;
	}
};

template<>
struct std::formatter<abnf2spirit::mime::parsed, char> {
	template<class context>
	// ReSharper disable once CppMemberFunctionMayBeStatic
	constexpr context::iterator parse(context& ctx) {
		return ctx.begin();
	}

	template<class context>
	// ReSharper disable once CppMemberFunctionMayBeStatic
	context::iterator format(
			const abnf2spirit::mime::parsed& parsed,
			context& ctx) const {

		std::ostringstream out{};
		out << parsed.type;
		for(const auto& parameter : parsed.parameters) {
			out << "; " << parameter.first << "=\"" << parameter.second << '"';
		}

		return std::ranges::copy(std::move(out).str(), ctx.out()).out;
	}
};

#ifndef __cpp_lib_format_path
template<>
struct std::formatter<std::filesystem::path, char> {
	template<class context>
	// ReSharper disable once CppMemberFunctionMayBeStatic
	constexpr context::iterator parse(context& ctx) {
		return ctx.begin();
	}

	template<class context>
	// ReSharper disable once CppMemberFunctionMayBeStatic
	context::iterator format(
			const std::filesystem::path& path,
			context& ctx) const {

		std::ostringstream out{};
		out << path.generic_string();

		return std::ranges::copy(std::move(out).str(), ctx.out()).out;
	}
};

template<>
struct std::formatter<std::filesystem::path, wchar_t> {
	template<class context>
	// ReSharper disable once CppMemberFunctionMayBeStatic
	constexpr context::iterator parse(context& ctx) {
		return ctx.begin();
	}

	template<class context>
	// ReSharper disable once CppMemberFunctionMayBeStatic
	context::iterator format(
			const std::filesystem::path& path,
			context& ctx) const {

		std::wostringstream out{};
		out << path.generic_wstring();

		return std::ranges::copy(std::move(out).str(), ctx.out()).out;
	}
};
#endif
