#pragma once
#include <map>
#include <string>
#include <common/int.h>
#include "input.hxx"
#include "keys.hxx"

namespace action {
    // A keybind. key/mouse button/gamepad button bindings are not mutually
    // exclusive, any of them being pressed will trigger the bind.
    struct bind {
        keyboard_key pc = KEY_UNKNOWN;
        keyboard_modifier pc_mod = keyboard_modifier(0);
        mouse_button mouse = MOUSE_UNKNOWN;
        gamepad_button gamepad = GAMEPAD_UNKNOWN;

        // Whether the bind was newly triggered this frame
        bool rising_edge(const input_t& cur_input = action::input, const input_t& last_input = action::prev_input) const noexcept;

        // Whether the bind was newly released this frame
        bool falling_edge(const input_t& cur_input = action::input, const input_t& last_input = action::prev_input) const noexcept;

        bind(keyboard_key key, gamepad_button gp) : pc(key), gamepad(gp) { }
        explicit bind(keyboard_key key, keyboard_modifier mod = keyboard_modifier(0)) : pc(key), pc_mod(mod) { }
        explicit bind(gamepad_button gp) : gamepad(gp) { }
        explicit bind(mouse_button button) : mouse(button) { }
        bind() = default;
    };

    // A single gameplay action, triggerable by 2 possible binds
    struct entry {
        bind main;
        bind alt;

        // Whether the action was newly triggered this frame
        bool rising_edge(const input_t& cur_input = action::input, const input_t& last_input = action::prev_input) const noexcept;

        // Whether the action was newly released this frame
        bool falling_edge(const input_t& cur_input = action::input, const input_t& last_input = action::prev_input) const noexcept;

        entry(bind b) : main(b) { }
        explicit entry(keyboard_key k) : main(bind(k)) { }
        explicit entry(gamepad_button b) : main(bind(b)) { }
        entry() = default;
    };

    typedef std::map<std::basic_string<char>, entry> map;
} // namespace action
