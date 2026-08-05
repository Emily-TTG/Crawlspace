#pragma once

#include <crawlspace/common/error.hpp>

#include <boost/preprocessor/control/iif.hpp>
#include <boost/preprocessor/punctuation/is_begin_parens.hpp>

namespace crawlspace {
	template<typename type>
	struct describe_by_value : std::bool_constant<
			std::is_pointer_v<type> ||
			std::is_convertible_v<type, std::string_view>> {};

	namespace detail {
		template<typename type>
		std::string describe_value(const type& value) {
			if constexpr(std::is_pointer_v<type>) {
				return std::format("{}", static_cast<const void*>(value));
			}
			else if constexpr(std::is_convertible_v<type, std::string_view>) {
				return std::format("\"{}\"", std::string_view(value));
			}
			else {
				return std::format("{}", value);
			}
		}

		template<typename type, bool as_value>
		class syscall_argument_holder {
		public:
			std::string_view spelling;
			const type& value;

		public:
			[[nodiscard]]
			std::string describe() const {
				if constexpr(as_value || describe_by_value<type>::value) {
					return describe_value(value);
				}
				else {
					return std::string(spelling);
				}
			}
		};

		template<typename type>
		constexpr syscall_argument_holder<std::remove_cvref_t<type>, false>
				syscall_argument(
				const std::string_view spelling,
				const type& value) {

			return { spelling, value };
		}

		template<typename type>
		constexpr syscall_argument_holder<std::remove_cvref_t<type>, true>
				syscall_value_argument(
				const std::string_view spelling,
				const type& value) {

			return { spelling, value };
		}

		template<typename... arguments>
		std::string describe_call(
				std::string_view name,
				const arguments&... args) {

			std::string list{};
			bool first = true;

			((list += std::exchange(first, false) ?
					"" :
					", ",
					list += args.describe()
			), ...);

			return std::format("{}({})", name, list);
		}

		class failed_if_negative_type {
		public:
			constexpr bool operator()(
					const std::signed_integral auto value) const noexcept {

				return value == -1;
			}
		};

		inline constexpr failed_if_negative_type failed_if_negative{};

		template<typename invoke, typename failed, typename... arguments>
		auto checked_syscall(
				const std::string_view name,
				invoke&& call,
				failed&& is_failure,
				const arguments&... args)
				-> boost::outcome_v2::result<
						decltype(call(args.value...)),
						boost::system::system_error> {

			const auto value = call(args.value...);
			const auto code = last_platform_error();

			if(!is_failure(value)) return value;

			return platform_system_error(code, describe_call(name, args...));
		}
	}

#define CRAWLSPACE_VALUE(value) (value)

#define CRAWLSPACE_SYSCALL_ARG(spelling, ...) \
		BOOST_PP_IIF( \
				BOOST_PP_IS_BEGIN_PARENS(__VA_ARGS__), \
				crawlspace::detail::syscall_value_argument, \
				crawlspace::detail::syscall_argument)(spelling, __VA_ARGS__)

#define CRAWLSPACE_SYSCALL_INVOKE(function) \
		[](auto&&... arguments) { \
			return function(static_cast<decltype(arguments)>(arguments)...); \
		}

#define CRAWLSPACE_SYSCALL_IF_1(failed, function, _0) \
		crawlspace::detail::checked_syscall( \
				#function, \
				CRAWLSPACE_SYSCALL_INVOKE(function), \
				failed, \
				CRAWLSPACE_SYSCALL_ARG(#_0, _0))

#define CRAWLSPACE_SYSCALL_IF_2(failed, function, _0, _1) \
		crawlspace::detail::checked_syscall( \
				#function, \
				CRAWLSPACE_SYSCALL_INVOKE(function), \
				failed, \
				CRAWLSPACE_SYSCALL_ARG(#_0, _0), \
				CRAWLSPACE_SYSCALL_ARG(#_1, _1))

#define CRAWLSPACE_SYSCALL_IF_3(failed, function, _0, _1, _2) \
		crawlspace::detail::checked_syscall( \
				#function, \
				CRAWLSPACE_SYSCALL_INVOKE(function), \
				failed, \
				CRAWLSPACE_SYSCALL_ARG(#_0, _0), \
				CRAWLSPACE_SYSCALL_ARG(#_1, _1), \
				CRAWLSPACE_SYSCALL_ARG(#_2, _2))

#define CRAWLSPACE_SYSCALL_IF_4(failed, function, _0, _1, _2, _3) \
		crawlspace::detail::checked_syscall( \
				#function, \
				CRAWLSPACE_SYSCALL_INVOKE(function), \
				failed, \
				CRAWLSPACE_SYSCALL_ARG(#_0, _0), \
				CRAWLSPACE_SYSCALL_ARG(#_1, _1), \
				CRAWLSPACE_SYSCALL_ARG(#_2, _2), \
				CRAWLSPACE_SYSCALL_ARG(#_3, _3))

#define CRAWLSPACE_SYSCALL_IF_5(failed, function, _0, _1, _2, _3, _4) \
		crawlspace::detail::checked_syscall( \
				#function, \
				CRAWLSPACE_SYSCALL_INVOKE(function), \
				failed, \
				CRAWLSPACE_SYSCALL_ARG(#_0, _0), \
				CRAWLSPACE_SYSCALL_ARG(#_1, _1), \
				CRAWLSPACE_SYSCALL_ARG(#_2, _2), \
				CRAWLSPACE_SYSCALL_ARG(#_3, _3), \
				CRAWLSPACE_SYSCALL_ARG(#_4, _4))

#define CRAWLSPACE_SYSCALL_1(function, _0) \
		crawlspace::detail::checked_syscall( \
				#function, \
				CRAWLSPACE_SYSCALL_INVOKE(function), \
				crawlspace::detail::failed_if_negative, \
				CRAWLSPACE_SYSCALL_ARG(#_0, _0))

#define CRAWLSPACE_SYSCALL_2(function, _0, _1) \
		crawlspace::detail::checked_syscall( \
				#function, \
				CRAWLSPACE_SYSCALL_INVOKE(function), \
				crawlspace::detail::failed_if_negative, \
				CRAWLSPACE_SYSCALL_ARG(#_0, _0), \
				CRAWLSPACE_SYSCALL_ARG(#_1, _1))

#define CRAWLSPACE_SYSCALL_3(function, _0, _1, _2) \
		crawlspace::detail::checked_syscall( \
				#function, \
				CRAWLSPACE_SYSCALL_INVOKE(function), \
				crawlspace::detail::failed_if_negative, \
				CRAWLSPACE_SYSCALL_ARG(#_0, _0), \
				CRAWLSPACE_SYSCALL_ARG(#_1, _1), \
				CRAWLSPACE_SYSCALL_ARG(#_2, _2))

#define CRAWLSPACE_SYSCALL_4(function, _0, _1, _2, _3) \
		crawlspace::detail::checked_syscall( \
				#function, \
				CRAWLSPACE_SYSCALL_INVOKE(function), \
				crawlspace::detail::failed_if_negative, \
				CRAWLSPACE_SYSCALL_ARG(#_0, _0), \
				CRAWLSPACE_SYSCALL_ARG(#_1, _1), \
				CRAWLSPACE_SYSCALL_ARG(#_2, _2), \
				CRAWLSPACE_SYSCALL_ARG(#_3, _3))

#define CRAWLSPACE_SYSCALL_5(function, _0, _1, _2, _3, _4) \
		crawlspace::detail::checked_syscall( \
				#function, \
				CRAWLSPACE_SYSCALL_INVOKE(function), \
				crawlspace::detail::failed_if_negative, \
				CRAWLSPACE_SYSCALL_ARG(#_0, _0), \
				CRAWLSPACE_SYSCALL_ARG(#_1, _1), \
				CRAWLSPACE_SYSCALL_ARG(#_2, _2), \
				CRAWLSPACE_SYSCALL_ARG(#_3, _3), \
				CRAWLSPACE_SYSCALL_ARG(#_4, _4))
}
