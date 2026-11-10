#pragma once

#include <RmlUi/Core/SystemInterface.h>

namespace crawlspace::client::rml {
	class system_interface final : public Rml::SystemInterface {
	private:
		std::shared_ptr<spdlog::logger> logger;

	public:
		explicit system_interface(const std::shared_ptr<spdlog::logger>&);
		~system_interface() override;

	public:
		double GetElapsedTime() override;
		bool LogMessage(Rml::Log::Type, const Rml::String&) override;

		// TODO(Emily): Need to implement the rest of the `SystemInterface`.
	};
}
