#pragma once

#include <crawlspace/common/allocator.hpp>

namespace crawlspace {
	template<typename type>
	tracy_allocator<type>::tracy_allocator(const char* pool) noexcept :
			pool(pool) {}

	template<typename type>
	template<typename other>
	tracy_allocator<type>::tracy_allocator(
			const tracy_allocator<other>& source) noexcept :
			pool(source.pool) {}

	template<typename type>
	type* tracy_allocator<type>::allocate(const std::size_t count) {
		const auto size = count * sizeof(type);

		// ReSharper disable once CppRedundantQualifier
		auto* result = static_cast<type*>(::operator new(size));

		if(const allocation_guard guard{}; guard) {
			CRAWLSPACE_PROFILE_ALLOC_POOL_CALLSTACK(result, size, pool);
		}

		return result;
	}

	template<typename type>
	void tracy_allocator<type>::deallocate(
			type* address,
			const std::size_t count) noexcept {

		if(const allocation_guard guard{}; guard) {
			CRAWLSPACE_PROFILE_FREE_POOL_CALLSTACK(address, pool);
		}

		::operator delete(address, count * sizeof(type));
	}

	template<typename type>
	bool tracy_allocator<type>::operator==(
			const tracy_allocator& other) const noexcept {

		return pool == other.pool;
	}
}
