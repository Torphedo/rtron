#include <glm/ext/quaternion_common.hpp>
#include <glm/ext/quaternion_trigonometric.hpp>

#include "action/action.hxx"
#include <common/util.h>

#include "camera.hxx"

using namespace action;

glm::vec3 camera::orbit_pos_by_angles() const noexcept {
    // Apply rotation to unit vector scaled by radius
    return orbit_angles * (glm::vec3(1, 0, 0) * radius);
}

glm::vec2 camera::get_cursor_delta(glm::vec2 cursor_pos) const noexcept {
    static glm::vec2 last_cursor = {};

    // Nullify movement unless click is held
    if (!action::input.mouse[MOUSE_LEFT]) {
        last_cursor = action::input.cursor;
    }

    glm::vec2 cursor_delta = (cursor_pos - last_cursor) * mouse_sens;

    // Save state so we can find the delta next time we're called
    last_cursor = cursor_pos;

    if (!action::in_deadzone(action::input.RS, deadzone)) {
        cursor_delta = action::input.RS * (mouse_sens * 5);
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

    const glm::vec2 cursor_delta = get_cursor_delta(input.cursor);
    const glm::vec2 scroll_delta = input.scroll - last_scroll;

    // Save state so we can find the delta next time we're called
    last_scroll = input.scroll;

    const float multiplier = delta_time * move_speed;
    const glm::vec2 LS = apply_deadzone(input.LS, deadzone);

    const float forward  = multiplier * ((input.keys[KEY_W] - input.keys[KEY_S]) - LS.y);
    const float side     = multiplier * ((input.keys[KEY_A] - input.keys[KEY_D]) - LS.x);
    float vertical = multiplier * ((input.keys[KEY_SPACE] - input.shift) + (input.RT - input.LT));

    const glm::vec3 cam_dir = facing();
    // Exclude vertical view component so it doesn't affect horizontal movement
    glm::vec3 horizontal = glm::normalize(glm::vec3(cam_dir.x, 0, cam_dir.z));
    const glm::vec3 cam_side = right();
    // Make forward/back move along camera vector in fly mode
    if (mode == CAMERA_FLY) {
        horizontal = cam_dir;
        vertical = 0; // Ignore the normal vertical movement keys
    }

    glm::vec3 pos_delta = horizontal * forward; // [Camera dir] * forward movement
    // Add [Camera dir rotated by 90 degrees] * side movement
    pos_delta += (cam_side * side);
    pos_delta.y += vertical;

    // Rotate along side axis for pitch
    orbit_angles = glm::angleAxis(cursor_delta.y, cam_side) * orbit_angles;
    orbit_angles = glm::angleAxis(cursor_delta.x, glm::vec3(0, 1, 0)) * orbit_angles;
    radius -= scroll_delta.y;
    radius = CLAMP(0.05f, radius, 256.0f); // Don't allow <= 0 or really high zoom

    // Update target pos using delta from user input
    pos += pos_delta;

    // Rendering breaks @ exactly 90 with Euler rotations, and we don't want to
    // be upside-down.
    // TODO: Change this now that we're using quaternions
    // orbit_angles.y = CLAMP(glm_rad(-89.999f), orbit_angles.y, glm_rad(89.999f));
}

glm::vec3 camera::facing() const noexcept {
    const glm::vec3 vec = glm::normalize(orbit_pos_by_angles());
    const float multiplier = (mode == CAMERA_ORBIT) ? -1 : 1;
    return vec * multiplier;
    // return glms_vec3_scale(vec, multiplier);
}

glm::vec3 camera::right() const noexcept {
    return glm::cross(camera_up, facing());
    // return glms_cross(camera_up, facing());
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
        orbit_angles = orbit_angles * flip_rot;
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

    const glm::mat4 res = glm::lookAt(position, view_target, camera_up);
    return res;
    // glm_lookat((float*)&position, (float*)&view_target, (float*)&camera_up, view_out);
}

glm::mat4 camera::proj_view() const noexcept {
    // Projection matrix
    glm::mat4 projection = {0};
    const GLFWvidmode* mode = glfwGetVideoMode(glfwGetPrimaryMonitor());
    const float aspect = (float)mode->width / (float)mode->height;
    projection = glm::perspectiveFovRH_NO(glm::radians(70.0f), float(mode->width), float(mode->height), 0.1f, 1000.0f);
    // glm_perspective_rh_no(glm::radians(70.0f), aspect, 0.1f, 1000.0f, projection);

    // Camera matrix
    const glm::mat4 view = view_matrix();
    return projection * view;
    // glm_mat4_mul(projection, view, (vec4*)out);
}
