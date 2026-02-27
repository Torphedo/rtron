#pragma once
/// @brief Input state & polling callbacks
#include <cmath>

#include <GLFW/glfw3.h>
#include <glm/vec2.hpp>
#include "keys.hxx"

namespace action {

// Complete input state for the keyboard, mouse, and controller(s)
struct input_t {
    bool keys[KEY_LAST]; // Keyboard keys

    // Modifier keys
    bool shift;
    bool control;
    bool alt;
    bool super; // AKA Windows key
    bool caps_lock;
    bool num_lock;

    bool mouse[MOUSE_LAST]; // Mouse buttons

    glm::vec2 cursor;
    glm::vec2 scroll;

    glm::vec2 LS; // Gamepad left stick
    glm::vec2 RS; // Gamepad right stick
    float LT; // Gamepad left trigger
    float RT; // Gamepad right trigger
    bool gamepad[GAMEPAD_LAST]; // Gamepad buttons

    /// @brief Generically get some keyboard/gamepad/mouse button
    /// @param The button enum you want to get
    /// @return 0 or 1. The type is signed so you can safely do subtraction.
    [[nodiscard]] s8 get(keyboard_key key) const noexcept;
    [[nodiscard]] s8 get(gamepad_button button) const noexcept;
    [[nodiscard]] s8 get(mouse_button button) const noexcept;
};

/// GLFW callback triggered on keyboard input
/// For glfwSetKeyCallback()
void update_key(GLFWwindow* window, int key, int scancode, int action, int mods);

/// GLFW callback triggered on mouse input
/// For glfwSetCursorPosCallback()
void update_cursor(GLFWwindow* window, double xpos, double ypos);

/// GLFW callback triggered on scroll wheel input
/// For glfwSetScrollCallback()
void update_scroll(GLFWwindow* window, double x, double y);

/// GLFW callback triggered on mouse button press
/// For glfwSetMouseButtonCallback()
void update_mouse_button(GLFWwindow* window, int button, int action, int mods);

/// Update modifier keys (shift, control, alt). Call this every frame.
void update_mods(GLFWwindow* window);

/// Collect gamepad state from up to 16 connected controllers
void update_gamepad();

/// Call this at the end of the frame to keep track of the previous frame's input.
void input_end_frame(GLFWwindow* window);

/// Globally accessible current input data
extern input_t input;

/// Globally accessible input data from last frame
extern input_t prev_input;

// Check if a key went from released to pressed this frame
bool rising_edge(keyboard_key key, const input_t& cur_input = input, const input_t& last_input = prev_input);

// Check if a button went from released to pressed this frame
bool rising_edge(gamepad_button button, const input_t& cur_input = input, const input_t& last_input = prev_input);

bool rising_edge(mouse_button button, const input_t& cur_input = input, const input_t& last_input = prev_input);

// Check if a key went from pressed to released this frame
template <typename T>
bool falling_edge(T key, const input_t& cur_input = input, const input_t& last_input = prev_input) {
    // This re-uses all rising edge overloads
    return rising_edge(key, last_input, cur_input);
}

static float apply_deadzone(float v, float deadzone) {
    return v * (fabsf(v) > deadzone); // Multiply by 0 when outside the deadzone
}

static glm::vec2 apply_deadzone(glm::vec2 v, float deadzone) {
    return {apply_deadzone(v.x, deadzone), apply_deadzone(v.y, deadzone)};
}

static bool in_deadzone(glm::vec2 v, float deadzone) {
    return v.x < deadzone && v.y < deadzone;
}

/// Deadzone for controllers
static constexpr float deadzone = 0.25f;

} // namespace action
