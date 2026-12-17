#pragma once

#include <crawlspace/client/config.hpp>
#include <crawlspace/client/display.hpp>
#include <crawlspace/client/event.hpp>
#include <crawlspace/client/ogre.hpp>

#include <crawlspace/client/rml/render.hpp>
#include <crawlspace/client/rml/system.hpp>

#include <crawlspace/common/data.hpp>
#include <crawlspace/common/state.hpp>
#include <crawlspace/common/world.hpp>

#include <OgreRoot.h>
#include <OgreLogManager.h>
#include <OgreGLPlugin.h>

namespace crawlspace::client {
	struct client_state {
		common_state common;

		client_config config;

		std::shared_ptr<spdlog::logger> logger;

		display window;

		ogre::log_listener log_listener;
		Ogre::LogManager log_manager;
		Ogre::GLPlugin gl_plugin;
		std::unique_ptr<Ogre::Root> ogre;
		std::shared_ptr<Ogre::SceneManager> scene_manager;
		// TODO(Emily): Ensure order of destruction.
		std::shared_ptr<Ogre::RenderWindow> render_window;

		std::unique_ptr<rml::render_interface> render_interface;
		std::unique_ptr<rml::system_interface> system_interface;
		// TODO(Emily): Might want to be decentralized if we allow in-world UI
		//              rendering.
		Rml::Context* rml;

		boost::asio::io_context event_context;
		dispatch event_dispatch;

		boost::asio::thread_pool io_pool;

		data_source local_data;
		std::shared_ptr<world> local_world;
	};
}
