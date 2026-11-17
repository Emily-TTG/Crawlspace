#pragma once

#include <OgreLog.h>

namespace crawlspace::client::ogre {
	class log_listener : public Ogre::LogListener {
	private:
		std::shared_ptr<spdlog::logger> logger;

		bool mask;

	public:
		// ReSharper disable once CppNonExplicitConvertingConstructor
		log_listener(const std::shared_ptr<spdlog::logger>&);
		~log_listener() override;

	public:
		log_listener(const log_listener&);
		log_listener& operator=(const log_listener&) noexcept;

		log_listener(log_listener&&) noexcept;
		log_listener& operator=(log_listener&&) noexcept;

	public:
		void set_masked(bool);

	public:
		void messageLogged(
				const Ogre::String&,
				Ogre::LogMessageLevel,
				bool,
				const Ogre::String&,
				bool&) override;
	};
}
