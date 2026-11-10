#include <crawlspace/client/event.inl>

#include <crawlspace/client/sdl/enum.hpp>

#include <magic_enum/magic_enum_utility.hpp>

namespace crawlspace::client {
	dispatch::dispatch(const std::shared_ptr<spdlog::logger>& logger) :
			logger(logger),
			close_requested(false) {}

	dispatch::~dispatch() = default;

	bool dispatch::should_close() const {
		return close_requested;
	}

	awaitable dispatch::handle(const SDL_Event instance) {
		awaitable match = [&] -> awaitable {
			SPDLOG_LOGGER_WARN(
					logger,
					"unmapped event type '{}'",
					instance.type);

			co_return;
		}();

		magic_enum::enum_for_each<SDL_EventType>(
				[&]<typename value_type>(const value_type value) {
					if(instance.type == value()) {
						match = dispatch_one<value()>(instance);
					}
				});

		co_await std::move(match);
	}

	template<SDL_EventType value>
	awaitable dispatch::dispatch_one(const SDL_Event instance) {
		if constexpr(value == SDL_EVENT_QUIT) {
			co_await event<value>(instance.quit);
		}
		else if constexpr(value >= SDL_EVENT_DISPLAY_FIRST &&
				value <= SDL_EVENT_DISPLAY_LAST) {

			co_await event<value>(instance.display);
		}
		else if constexpr(value >= SDL_EVENT_WINDOW_FIRST &&
				value <= SDL_EVENT_WINDOW_LAST) {

			co_await event<value>(instance.window);
		}
		else if constexpr(value == SDL_EVENT_KEY_DOWN ||
				value == SDL_EVENT_KEY_UP) {

			co_await event<value>(instance.key);
		}
		else if constexpr(value == SDL_EVENT_TEXT_EDITING) {
			co_await event<value>(instance.edit);
		}
		else if constexpr(value == SDL_EVENT_TEXT_INPUT) {
			co_await event<value>(instance.text);
		}
		else if constexpr(value == SDL_EVENT_KEYBOARD_ADDED ||
				value == SDL_EVENT_KEYBOARD_REMOVED) {

			co_await event<value>(instance.kdevice);
		}
		else if constexpr(value == SDL_EVENT_TEXT_EDITING_CANDIDATES) {
			co_await event<value>(instance.edit_candidates);
		}
		else if constexpr(value == SDL_EVENT_MOUSE_MOTION) {
			co_await event<value>(instance.motion);
		}
		else if constexpr(value == SDL_EVENT_MOUSE_BUTTON_DOWN ||
				value == SDL_EVENT_MOUSE_BUTTON_UP) {

			co_await event<value>(instance.button);
		}
		else if constexpr(value == SDL_EVENT_MOUSE_WHEEL) {
			co_await event<value>(instance.wheel);
		}
		else if constexpr(value == SDL_EVENT_MOUSE_ADDED ||
				value == SDL_EVENT_MOUSE_REMOVED) {

			co_await event<value>(instance.mdevice);
		}
		else if constexpr(value == SDL_EVENT_JOYSTICK_AXIS_MOTION) {
			co_await event<value>(instance.jaxis);
		}
		else if constexpr(value == SDL_EVENT_JOYSTICK_BALL_MOTION) {
			co_await event<value>(instance.jball);
		}
		else if constexpr(value == SDL_EVENT_JOYSTICK_HAT_MOTION) {
			co_await event<value>(instance.jhat);
		}
		else if constexpr(value == SDL_EVENT_JOYSTICK_BUTTON_DOWN ||
				value == SDL_EVENT_JOYSTICK_BUTTON_UP) {

			co_await event<value>(instance.jbutton);
		}
		else if constexpr(value == SDL_EVENT_JOYSTICK_ADDED ||
				value == SDL_EVENT_JOYSTICK_REMOVED) {

			co_await event<value>(instance.jdevice);
		}
		else if constexpr(value == SDL_EVENT_JOYSTICK_BATTERY_UPDATED) {
			co_await event<value>(instance.jbattery);
		}
		else if constexpr(value == SDL_EVENT_GAMEPAD_AXIS_MOTION) {
			co_await event<value>(instance.gaxis);
		}
		else if constexpr(value == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
				value == SDL_EVENT_GAMEPAD_BUTTON_UP) {

			co_await event<value>(instance.gbutton);
		}
		else if constexpr(value == SDL_EVENT_GAMEPAD_ADDED ||
				value == SDL_EVENT_GAMEPAD_REMOVED) {

			co_await event<value>(instance.gdevice);
		}
		else if constexpr(value == SDL_EVENT_GAMEPAD_TOUCHPAD_DOWN ||
				value == SDL_EVENT_GAMEPAD_TOUCHPAD_MOTION ||
				value == SDL_EVENT_GAMEPAD_TOUCHPAD_UP) {

			co_await event<value>(instance.gtouchpad);
		}
		else if constexpr(value == SDL_EVENT_GAMEPAD_SENSOR_UPDATE) {
			co_await event<value>(instance.gsensor);
		}
		else if constexpr(value == SDL_EVENT_FINGER_DOWN ||
				value == SDL_EVENT_FINGER_UP ||
				value == SDL_EVENT_FINGER_MOTION ||
				value == SDL_EVENT_FINGER_CANCELED) {

			co_await event<value>(instance.tfinger);
		}
		else if constexpr(value == SDL_EVENT_PINCH_BEGIN ||
				value == SDL_EVENT_PINCH_UPDATE ||
				value == SDL_EVENT_PINCH_END) {

			co_await event<value>(instance.pinch);
		}
		else if constexpr(value == SDL_EVENT_CLIPBOARD_UPDATE) {
			co_await event<value>(instance.clipboard);
		}
		else if constexpr(value == SDL_EVENT_DROP_FILE ||
				value == SDL_EVENT_DROP_TEXT ||
				value == SDL_EVENT_DROP_BEGIN ||
				value == SDL_EVENT_DROP_COMPLETE ||
				value == SDL_EVENT_DROP_POSITION) {

			co_await event<value>(instance.drop);
		}
		else if constexpr(value == SDL_EVENT_AUDIO_DEVICE_ADDED ||
				value == SDL_EVENT_AUDIO_DEVICE_REMOVED ||
				value == SDL_EVENT_AUDIO_DEVICE_FORMAT_CHANGED) {

			co_await event<value>(instance.adevice);
		}
		else if constexpr(value == SDL_EVENT_CLIPBOARD_UPDATE) {
			co_await event<value>(instance.sensor);
		}
		else if constexpr(value == SDL_EVENT_PEN_PROXIMITY_IN ||
				value == SDL_EVENT_PEN_PROXIMITY_OUT) {

			co_await event<value>(instance.pproximity);
		}
		else if constexpr(value == SDL_EVENT_PEN_DOWN ||
				value == SDL_EVENT_PEN_UP) {

			co_await event<value>(instance.ptouch);
		}
		else if constexpr(value == SDL_EVENT_PEN_BUTTON_DOWN ||
				value == SDL_EVENT_PEN_BUTTON_UP) {

			co_await event<value>(instance.pbutton);
		}
		else if constexpr(value == SDL_EVENT_PEN_MOTION) {
			co_await event<value>(instance.pmotion);
		}
		else if constexpr(value == SDL_EVENT_PEN_AXIS) {
			co_await event<value>(instance.paxis);
		}
		else if constexpr(value == SDL_EVENT_CAMERA_DEVICE_ADDED ||
				value == SDL_EVENT_CAMERA_DEVICE_REMOVED ||
				value == SDL_EVENT_CAMERA_DEVICE_APPROVED ||
				value == SDL_EVENT_CAMERA_DEVICE_DENIED) {

			co_await event<value>(instance.cdevice);
		}
		else if constexpr(value == SDL_EVENT_RENDER_TARGETS_RESET ||
				value == SDL_EVENT_RENDER_DEVICE_RESET ||
				value == SDL_EVENT_RENDER_DEVICE_LOST) {

			co_await event<value>(instance.render);
		}
		else {
			co_await event<value>();
		}
	}
}
