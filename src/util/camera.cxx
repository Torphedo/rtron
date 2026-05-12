#include "camera.hxx"
#include <glm/ext/quaternion_trigonometric.hpp>
#include <common/util.h>

#include <action/action.hxx>

using namespace action;

glm::vec3 camera::orbit_pos_by_angles() const noexcept {
    // Apply rotation to unit vector scaled by radius
    return orbit_angles * (glm::vec3(1, 0, 0) * radius);
}

glm::vec2 camera::get_cursor_delta(glm::vec2 cursor_pos) noexcept {
    // Nullify movement unless click is held
    if (!action::input.get(MOUSE_LEFT)) {
        last_cursor = action::input.cursor;
    }

    glm::vec2 cursor_delta = (cursor_pos - last_cursor) * mouse_sens;

    // Save state so we can find the delta next time we're called
    last_cursor = cursor_pos;

    if (!action::in_deadzone(action::input.RS, deadzone)) {
        cursor_delta = action::input.RS * mouse_sens;
    }

    // Invert sign as needed.
    if (invert_mouse_x) {
        cursor_delta.x = -cursor_delta.x;
    }
    if (invert_mouse_y) {
        cursor_delta.y = -cursor_delta.y;
    }

    return cursor_delta;
}

void camera::update(double delta_time) noexcept {
    static glm::vec2 last_scroll = {};

    if (rising_edge(MOUSE_MIDDLE)) {
        set_mode(camera_mode((mode + 1) % CAMERA_MODE_ENUM_MAX));
    }
    const glm::vec2 cursor_delta = get_cursor_delta(input.cursor);
    const glm::vec2 scroll_delta = input.scroll - last_scroll;

    // Save state so we can find the delta next time we're called
    last_scroll = input.scroll;

    const float multiplier = delta_time * move_speed;

    const float forward = multiplier * ((input.get(KEY_W) - input.get(KEY_S)) - input.LS.y);
    const float side    = multiplier * ((input.get(KEY_A) - input.get(KEY_D)) - input.LS.x);
    float vertical = multiplier * ((input.get(KEY_SPACE) - input.shift) + (input.RT - input.LT));

    const glm::vec3 cam_dir = facing();

    // Horizontal plane of camera dir, so vertical angle doesn't affect horizontal movement
    glm::vec3 horizontal = glm::normalize(glm::vec3(cam_dir.x, 0, cam_dir.z));
    const glm::vec3 cam_side = right();
    // Make forward/back move along camera vector in fly mode
    if (mode == CAMERA_FLY) {
        horizontal = cam_dir;
        vertical = 0; // Ignore the normal vertical movement keys
    }

    glm::vec3 pos_delta = (horizontal * forward) + (cam_side * side);
    pos_delta.y += vertical;

    // Update target pos
    pos += pos_delta;

    // Rotate along side axis for pitch
    orbit_angles = glm::angleAxis(cursor_delta.y, cam_side) * orbit_angles;
    orbit_angles = glm::angleAxis(cursor_delta.x, camera_up) * orbit_angles;

    radius -= scroll_delta.y;
    radius = CLAMP(0.05f, radius, 256.0f); // Don't allow <= 0 or really high zoom
}

glm::vec3 camera::eye() const noexcept {
    glm::vec3 position = pos;
    glm::vec3 view_target = pos + orbit_pos_by_angles();
    if (mode == CAMERA_ORBIT) {
        std::swap(position, view_target);
    }

    return position;
}

glm::vec3 camera::facing() const noexcept {
    const glm::vec3 vec = glm::normalize(orbit_pos_by_angles());
    const float multiplier = (mode == CAMERA_ORBIT) ? -1 : 1;
    return vec * multiplier;
}

glm::vec3 camera::right() const noexcept {
    return glm::normalize(glm::cross(camera_up, facing()));
}

void camera::set_mode(camera_mode new_mode) noexcept {
    if (new_mode == mode) {
        return; // Nothing to do.
    }

    switch (new_mode) {
        case CAMERA_ORBIT:
            mouse_sens = 0.015f;
            break;
        default:
        case CAMERA_FLY:
            mouse_sens = 0.005f;
            break;
    }

    // If entering or leaving orbit mode, the target will be swapped with the
    // camera. We need to face the opposite direction to correct for the change
    bool needs_view_flip = (mode == CAMERA_ORBIT || new_mode == CAMERA_ORBIT);

    const glm::quat flip_rot(glm::vec3(glm::radians(180.0f), glm::radians(180.0f), 0));
    if (needs_view_flip) {
        orbit_angles *= flip_rot;
    }
    
    // Set mode
    mode = new_mode;
}

glm::mat4 camera::view_matrix() const noexcept {
    glm::vec3 position = pos;
    glm::vec3 view_target = pos + orbit_pos_by_angles();
    if (mode == CAMERA_ORBIT) {
        std::swap(position, view_target);
    }

    return glm::lookAt(position, view_target, camera_up);
}

glm::mat4 camera::proj_view() const noexcept {
    // Projection matrix
    glm::mat4 projection = {0};
    const GLFWvidmode* mode = glfwGetVideoMode(glfwGetPrimaryMonitor());
    if (orthographic) {
        const float height = (float)mode->height / 50.0f;
        const float width = (float)mode->width / 50.0f;
        projection = glm::orthoRH_NO(width, -width, height, -height, near, far);
    } else {
        projection = glm::perspectiveFovRH_NO(fov_angle, float(mode->width), float(mode->height), near, far);
    }

    // Camera matrix
    const glm::mat4 view = view_matrix();
    return projection * view;
}

void camera::lookat(glm::vec3 target) noexcept {
    const glm::vec3 dir = glm::normalize(target - pos);
    const glm::vec3 source = glm::vec3(1, 0, 0);
    const float rotation_mag = acos(glm::dot(source, dir));
    glm::vec3 rotation_axis = glm::cross(source, dir);
    if (glm::length(rotation_axis) == 0) {
        rotation_axis = source;
    }

    orbit_angles = glm::angleAxis(rotation_mag, rotation_axis);
}
