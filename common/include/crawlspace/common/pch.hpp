#pragma once

// TODO(Emily): Review whether all included here actually benefits from
//              being in the PCH.

#include <atomic>
#include <array>
#include <bit>
#include <concepts>
#include <filesystem>
#include <format>
#include <functional>
#include <future>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <queue>
#include <ranges>
#include <string>
#include <string_view>
#include <tuple>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>
#include <version>

#include <cerrno>
#include <csignal>
#include <cstdint>
#include <cstddef>
#include <cstring>

// NOTE(Emily): Boost's `error_code` formatter prints `category:value` rather
//              than the message. Only suppress that one.
//              This must come before any other Boost include.
#include <boost/config.hpp>
#ifndef BOOST_NO_CXX20_HDR_FORMAT
# define BOOST_NO_CXX20_HDR_FORMAT
# include <boost/system/error_code.hpp>
# undef BOOST_NO_CXX20_HDR_FORMAT
#endif

#include <boost/container/stable_vector.hpp>

#include <boost/unordered/concurrent_flat_map.hpp>
#include <boost/unordered/unordered_flat_map.hpp>

#include <boost/mp11.hpp>

#include <boost/outcome/result.hpp>

#include <boost/pfr/functions_for.hpp>

#include <boost/url/url.hpp>

#include <boost/uuid/uuid.hpp>

#include <entt/entt.hpp>

#include <frozen/string.h>
#include <frozen/unordered_map.h>

#include <function2/function2.hpp>

#include <glm/vec3.hpp>

#include <magic_enum/magic_enum.hpp>

#define SPDLOG_FUNCTION static_cast<const char*>(__PRETTY_FUNCTION__)
#include <spdlog/spdlog.h>

#define LLFIO_DISABLE_ABI_PERMUTATION
#include <llfio/v2.0/llfio.hpp>

#include <simdjson.h>

using namespace std::string_view_literals;
using namespace std::chrono_literals;
