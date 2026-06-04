#pragma once
#include <common/int.h>
#include <glm/vec3.hpp>

/// @brief Wrapper class for rendering to a texture
///
/// The basic functionality is pretty simple, mostly coming from here:
/// https://learnopengl.com/Advanced-OpenGL/Framebuffers
struct framebuffer {
    bool initialized = false;
    u16 width = 0;
    u16 height = 0;

    // Custom framebuffer that can be rendered to
    gl_obj fbo = 0;

    // Color texture that backs the framebuffer. Render this to see the current
    // contents of the framebuffer
    gl_obj color_tex = 0;

    // Depth buffer to back the framebuffer's depth test
    gl_obj depth_tex = 0;

    // Set up a custom framebuffer. Returns whether it succeeded, you can also
    // check the [initialized] member.
    bool setup(u16 new_width, u16 new_height, bool use_color = true, bool use_depth_stencil = true) noexcept;

    void destroy() noexcept;

    // Simple wrapper methods for those who like them
    void bind() const noexcept;
    void unbind() const noexcept;

    void clearColor(glm::vec3 color = {}) const noexcept;
    void clearDepth(float value = 0) const noexcept;

    void set_wireframe(bool state) const noexcept;
    void set_backface_cull(bool state) const noexcept;
};