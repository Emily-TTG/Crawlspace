#pragma once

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
