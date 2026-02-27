#include "input.hxx"
#include <cstring>
#include <glm/common.hpp> // For glm::clamp()

#include <common/int.h>
#include "keys.hxx"

namespace action {
input_t input = {};
input_t prev_input = {};

s8 input_t::get(keyboard_key key) const noexcept {
    return s8(keys[key]);
}

s8 input_t::get(gamepad_button button) const noexcept {
    return s8(gamepad[button]);
}

s8 input_t::get(mouse_button button) const noexcept {
    return s8(mouse[button]);
}

void update_key(GLFWwindow* window, int key, int scancode, int action, int mods) {
    // RELEASE is 0, and both PRESS and REPEAT are > 0. So we can pass the
    // action code directly as a bool, and it will toggle the state correctly.
    const bool state = action != GLFW_RELEASE;
    assert(key <= ARRAY_SIZE(input.keys));
    input.keys[key] = state;

    // Toggle the modifier keys if they're being held
    input.shift     = (!input.shift & (mods & GLFW_MOD_SHIFT));
    input.control   = (!input.control & (mods & GLFW_MOD_CONTROL));
    input.alt       = (!input.alt & (mods & GLFW_MOD_ALT));
    input.super     = (!input.super & (mods & GLFW_MOD_SUPER));
    input.caps_lock = (!input.caps_lock & (mods & GLFW_MOD_CAPS_LOCK));
    input.num_lock  = (!input.num_lock & (mods & GLFW_MOD_NUM_LOCK));
}

void update_scroll(GLFWwindow* window, double x, double y) {
    input.scroll += glm::vec2(x, y);
}

void update_cursor(GLFWwindow* window, double x, double y) {
    input.cursor = glm::vec2(x, y);
}

void update_mouse_button(GLFWwindow* window, int button, int action, int mods) {
    assert(button <= ARRAY_SIZE(input.mouse));
    input.mouse[button] = action;
}

void set_glfw_callbacks(GLFWwindow* window) {
    glfwSetKeyCallback(window, action::update_key);
    glfwSetCursorPosCallback(window, action::update_cursor);
    glfwSetScrollCallback(window, action::update_scroll);
    glfwSetMouseButtonCallback(window, action::update_mouse_button);
}

/// Update modifier keys (shift, control, alt). Call this every frame.
void update_mods(GLFWwindow* window) {
    input.keys[KEY_LEFT_SHIFT] = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT);
    input.keys[KEY_RIGHT_SHIFT] = glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT);
    input.shift = input.keys[KEY_LEFT_SHIFT] | input.keys[KEY_RIGHT_SHIFT];

    input.keys[KEY_LEFT_CONTROL] = glfwGetKey(window, GLFW_KEY_LEFT_CONTROL);
    input.keys[KEY_RIGHT_CONTROL] = glfwGetKey(window, GLFW_KEY_RIGHT_CONTROL);
    input.control = input.keys[KEY_LEFT_CONTROL] | input.keys[KEY_RIGHT_CONTROL];

    input.keys[KEY_LEFT_ALT] = glfwGetKey(window, GLFW_KEY_LEFT_ALT);
    input.keys[KEY_RIGHT_ALT] = glfwGetKey(window, GLFW_KEY_RIGHT_ALT);
    input.alt = input.keys[KEY_LEFT_ALT] | input.keys[KEY_RIGHT_ALT];
}

/// Collect gamepad state from up to 16 connected controllers
void update_gamepad() {
    // Wipe previous gamepad state
    input.LS = {};
    input.RS = {};
    input.LT = 0.0f;
    input.RT = 0.0f;
    memset(&input.gamepad, 0, sizeof(input.gamepad));

    for (u8 i = 0; i < GLFW_JOYSTICK_LAST; i++) {
        if (!glfwJoystickIsGamepad(i)) {
            // If it doesn't have gamepad mappings, it's not usable for us
            continue;
        }

        GLFWgamepadstate gamepad = {0};
        glfwGetGamepadState(i, &gamepad); // Get input

        // Handle deadzone
        for (u8 j = GAMEPAD_AXIS_FIRST; j < GAMEPAD_AXIS_LAST; j++) {
            if (gamepad.axes[j] < deadzone) {
                gamepad.axes[j] = 0;
            }
        }

        // Sum up stick inputs from all available controllers
        input.LS.x += gamepad.axes[GLFW_GAMEPAD_AXIS_LEFT_X];
        input.LS.y += gamepad.axes[GLFW_GAMEPAD_AXIS_LEFT_Y];
        input.RS.x += gamepad.axes[GLFW_GAMEPAD_AXIS_RIGHT_X];
        input.RS.y += gamepad.axes[GLFW_GAMEPAD_AXIS_RIGHT_Y];
        input.LT += gamepad.axes[GLFW_GAMEPAD_AXIS_LEFT_TRIGGER];
        input.RT += gamepad.axes[GLFW_GAMEPAD_AXIS_RIGHT_TRIGGER];

        // Set a button "on" if any of the controllers have it pressed
        for (u8 j = GAMEPAD_FIRST; j < GAMEPAD_LAST; j++) {
            input.gamepad[j] |= gamepad.buttons[j];
        }
    }

    // If for some reason someone is moving sticks on multiple controllers at
    // once, keep the results within range.
    input.LS = glm::clamp(input.LS, -1.0f, 1.0f);
    input.RS = glm::clamp(input.RS, -1.0f, 1.0f);
    input.LT = CLAMP(-1.0f, input.LT, 1.0f);
    input.RT = CLAMP(-1.0f, input.RT, 1.0f);
}

void input_end_frame(GLFWwindow* window) {
    action::update_mods(window);
    action::update_gamepad();
    prev_input = input;
}

bool rising_edge(keyboard_key key, const input_t& cur_input, const input_t& last_input) {
    return cur_input.keys[key] && !last_input.keys[key];
}

bool rising_edge(gamepad_button button, const input_t& cur_input, const input_t& last_input) {
    return cur_input.gamepad[button] && !last_input.gamepad[button];
}

bool rising_edge(mouse_button button, const input_t& cur_input, const input_t& last_input) {
    return cur_input.mouse[button] && !last_input.mouse[button];
}

} // namespace action
