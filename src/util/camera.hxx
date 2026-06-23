#pragma once
#include <glm/ext/quaternion_float.hpp>
#include <common/int.h>

// Up axis for our camera is +Y
static const glm::vec3 camera_up(0, 1, 0);

typedef enum : u8 {
    CAMERA_ORBIT, // 3rd-person dual-stick style
    CAMERA_POV, // POV Minecraft-style
    CAMERA_FLY, // Flying (freecam style, like Source Engine spectator)
    CAMERA_MODE_ENUM_MAX,
}camera_mode;

struct camera {
    glm::vec3 pos = {}; // Position of the viewer
    glm::quat orbit_angles = glm::identity<glm::quat>();
    float radius = 30.0f;
    float move_speed = 10.0f;
    float mouse_sens = 0.015f;

    // Projection settings
    float fov_angle = glm::radians(70.0f);
    float near = 0.1f;
    float far = 1100.0f;

    float ortho_size = 30.0f; // Size of the view frustum in orthographic mode
    bool orthographic = false;

    glm::vec2 last_cursor = {};

    bool invert_mouse_x = true;
    bool invert_mouse_y = false;
    camera_mode mode = CAMERA_ORBIT;

    /// @brief Updates the camera mode.
    ///
    /// Use this instead of accessing the field directly, otherwise it may break.
    /// @param cam The camera to modify
    /// @param new_mode The new mode to use
    void set_mode(camera_mode new_mode) noexcept;

    /// @brief Update the camera state (should be called each frame)
    /// @param The camera to modify
    /// @param delta_time Time elapsed since the last call
    void update(double delta_time) noexcept;

    /// @brief Gets the unit direction vector the camera is looking
    glm::vec3 facing() const noexcept;

    /// @brief Unit vector pointing to the right from the user's perspective
    glm::vec3 right() const noexcept;

    /// @brief Get the position of the eye as seen by the user
    glm::vec3 eye() const noexcept;

    // Get just the camera transform
    glm::mat4 view_matrix() const noexcept;

    // Get just the projection transform
    glm::mat4 proj_matrix() const noexcept;

    // Get combined projection & view matrix for the current camera position
    glm::mat4 proj_view() const noexcept;

    void lookat(glm::vec3 target) noexcept;

private:
    /// @brief Get camera position relative to the orbit center point
    glm::vec3 orbit_pos_by_angles() const noexcept;

    /// @brief Screenspace cursor movement since last frame.
    ///
    /// This alos applies mouse inversion if needed, and the gamepad's right stick.
    glm::vec2 get_cursor_delta(glm::vec2 cursor_pos) noexcept;
};
