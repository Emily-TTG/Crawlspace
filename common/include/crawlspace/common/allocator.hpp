#pragma once

#include <crawlspace/common/profile.hpp>

namespace crawlspace {
	namespace detail {
		[[nodiscard]]
		inline bool& allocation_reporting() noexcept;
	}

	class allocation_guard {
	private:
		bool held;

	public:
		allocation_guard() noexcept;
		~allocation_guard();

		allocation_guard(const allocation_guard&) = delete;
		allocation_guard& operator=(const allocation_guard&) noexcept = delete;

		allocation_guard(allocation_guard&&) noexcept = delete;
		allocation_guard& operator=(allocation_guard&&) noexcept = delete;

	public:
		[[nodiscard]]
		explicit operator bool() const noexcept;
	};

	class tracy_memory_resource final : public std::pmr::memory_resource {
	private:
		const char* pool;

		memory_resource* upstream;

	public:
		explicit tracy_memory_resource(
				const char* = profile::pool::general,
				memory_resource* = std::pmr::get_default_resource())
				noexcept;

		~tracy_memory_resource() override;

		tracy_memory_resource(const tracy_memory_resource&) = delete;
		tracy_memory_resource& operator=(
				const tracy_memory_resource&) noexcept = delete;

		tracy_memory_resource(tracy_memory_resource&&) noexcept = delete;
		tracy_memory_resource& operator=(
				tracy_memory_resource&&) noexcept = delete;

	public:
		[[nodiscard]]
		const char* get_pool() const noexcept;

		/*
		 * Reports a bulk release -- a monotonic upstream's `release()` frees
		 * everything at once, and individual frees can neither be reported nor
		 * omitted without the pool reading as a mass leak.
		 */
		void discard() const;

	private:
		void* do_allocate(std::size_t, std::size_t) override;
		void do_deallocate(void*, std::size_t, std::size_t) override;

		[[nodiscard]]
		bool do_is_equal(const memory_resource&) const noexcept override;
	};

	template<typename type>
	class tracy_allocator {
		template<typename other>
		friend class tracy_allocator;

	public:
		using value_type = type;

	private:
		const char* pool;

	public:
		explicit tracy_allocator(
				const char* = profile::pool::general) noexcept;

		// Implicit: rebinding relies on the conversion.
		template<typename other>
		explicit tracy_allocator(const tracy_allocator<other>&) noexcept; // NOLINT(*-explicit-constructor)

	public:
		[[nodiscard]]
		type* allocate(std::size_t);

		void deallocate(type*, std::size_t) noexcept;

		[[nodiscard]]
		bool operator==(const tracy_allocator&) const noexcept;
	};
}
