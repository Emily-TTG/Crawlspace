#pragma once

namespace crawlspace::component {
#define CRAWLSPACE_TRANSFORM_(name_) \
		template<typename vector> \
		struct name_ { \
			vector translation{}; \
			vector rotation{}; \
			vector scale{ 1.0f, 1.0f, 1.0f }; \
		};

	CRAWLSPACE_TRANSFORM_([[gnu::packed]] transform_packed);
	CRAWLSPACE_TRANSFORM_(transform_unpacked);

#undef CRAWLSPACE_TRANSFORM_

	template<typename vector, bool packed = false>
	using transform = std::conditional_t<
			packed,
			transform_packed<vector>,
			transform_unpacked<vector>>;
}
