#pragma once

#include <crawlspace/common/profile.hpp>

#include <boost/asio/streambuf.hpp>

#include <mimalloc.h>

namespace crawlspace {
	namespace detail {
		[[nodiscard]]
		bool& allocation_reporting() noexcept;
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

	enum class heap_release {
		migrate,
		destroy
	};

	class mimalloc_memory_resource final : public std::pmr::memory_resource {
	private:
		mi_heap_t* heap;

		heap_release release;
		bool owned;

	public:
		mimalloc_memory_resource() noexcept;
		explicit mimalloc_memory_resource(heap_release);
		explicit mimalloc_memory_resource(mi_heap_t*) noexcept;

		~mimalloc_memory_resource() override;

		mimalloc_memory_resource(const mimalloc_memory_resource&) = delete;
		mimalloc_memory_resource& operator=(
				const mimalloc_memory_resource&) noexcept = delete;

		mimalloc_memory_resource(mimalloc_memory_resource&&) noexcept = delete;
		mimalloc_memory_resource& operator=(
				mimalloc_memory_resource&&) noexcept = delete;

	public:
		[[nodiscard]]
		mi_heap_t* native_handle() const noexcept;

		[[nodiscard]]
		bool bulk_release() const noexcept;

		void collect(bool = false) const;

	private:
		void* do_allocate(std::size_t, std::size_t) override;
		void do_deallocate(void*, std::size_t, std::size_t) override;

		[[nodiscard]]
		bool do_is_equal(const memory_resource&) const noexcept override;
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

		void discard() const;

	private:
		void* do_allocate(std::size_t, std::size_t) override;
		void do_deallocate(void*, std::size_t, std::size_t) override;

		[[nodiscard]]
		bool do_is_equal(const memory_resource&) const noexcept override;
	};

	template<typename type>
	using pool_allocator = std::pmr::polymorphic_allocator<type>;

	// TODO(Emily): Not owned by an allocator. All `pmr::vector` usages need to
	//              be reviewed.
	using byte_buffer = std::pmr::vector<std::byte>;

	using packet_streambuf = boost::asio::basic_streambuf<pool_allocator<char>>;

	class allocator_scope {
	private:
		std::pmr::memory_resource* previous;

	public:
		allocator_scope();
		~allocator_scope();

		allocator_scope(const allocator_scope&) = delete;
		allocator_scope& operator=(const allocator_scope&) noexcept = delete;

		allocator_scope(allocator_scope&&) noexcept = delete;
		allocator_scope& operator=(allocator_scope&&) noexcept = delete;
	};

	namespace pools {
		[[nodiscard]]
		std::pmr::memory_resource* coroutine();

		[[nodiscard]]
		std::pmr::memory_resource* packet();

		[[nodiscard]]
		std::pmr::memory_resource* world();

		[[nodiscard]]
		std::pmr::memory_resource* ecs();

		[[nodiscard]]
		std::pmr::memory_resource* database();

		[[nodiscard]]
		std::pmr::memory_resource* general();
	}
}
