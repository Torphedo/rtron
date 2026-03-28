#pragma once
/// @brief Input state & polling callbacks
#include <cmath>

#include <GLFW/glfw3.h>
#include <glm/vec2.hpp>
#include "keys.hxx"
#include "glm/common.hpp"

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
    [[nodiscard]] s8 get(keyboard_modifier key) const noexcept;
    [[nodiscard]] s8 get(gamepad_button button) const noexcept;
    [[nodiscard]] s8 get(mouse_button button) const noexcept;
};

// GLFW callback triggered on keyboard input
// For glfwSetKeyCallback()
void update_key(GLFWwindow* window, int key, int scancode, int action, int mods);

// GLFW callback triggered on mouse input
// For glfwSetCursorPosCallback()
void update_cursor(GLFWwindow* window, double xpos, double ypos);

// GLFW callback triggered on scroll wheel input
// For glfwSetScrollCallback()
void update_scroll(GLFWwindow* window, double x, double y);

// GLFW callback triggered on mouse button press
// For glfwSetMouseButtonCallback()
void update_mouse_button(GLFWwindow* window, int button, int action, int mods);

// Update all GLFW input callbacks to point to the action system
void set_glfw_callbacks(GLFWwindow* window);

// Call this at the start of each frame to keep all input state updated
void input_begin_frame(GLFWwindow* window);

// Call this at the end of each frame to keep all input state updated
void input_end_frame();

// Globally accessible current input data
extern input_t input;

// Globally accessible input data from last frame
extern input_t prev_input;

// Check if a key was newly pressed this frame
template <typename T>
bool rising_edge(T key, const input_t& cur_input = input, const input_t& last_input = prev_input) {
    // This re-uses all overloads for all enum-defined buttons
    return cur_input.get(key) && !last_input.get(key);
}

// Check if a key was newly released this frame
template <typename T>
bool falling_edge(T key, const input_t& cur_input = input, const input_t& last_input = prev_input) {
    // This re-uses all rising edge overloads
    return rising_edge(key, last_input, cur_input);
}

static float apply_deadzone(float v, float deadzone) {
    return (fabsf(v) < deadzone) ? 0 : v; // Snap to 0 if below deadzone
}

static glm::vec2 apply_deadzone(glm::vec2 v, float deadzone) {
    return {apply_deadzone(v.x, deadzone), apply_deadzone(v.y, deadzone)};
}

static bool in_deadzone(glm::vec2 v, float deadzone) {
    v = glm::abs(v);
    return v.x < deadzone && v.y < deadzone;
}

// Deadzone for controllers
static constexpr float deadzone = 0.25f;

} // namespace action
