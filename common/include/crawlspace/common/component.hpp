#pragma once

namespace crawlspace::component {
	template<typename vector>
	struct transform {
		vector translation;
		vector rotation;
		vector scale;
	};
}
