#pragma once
#include <optional>
#include <GLFW/glfw3.h>
#include <common/int.h>

#include "camera.hxx"
#include "framebuffer.hxx"

static const double FRAMETIME_24FPS = 1.0 / 24.0;

struct render_context {
    // Whether the viewport has been set up and can be rendered to.
    bool initialized = false;

    double one_frame_ago = 0.0;
    double two_frames_ago = 0.0;
    double delta_time = 0.0; // Measured in seconds

    u32 anim_id = 0;
    float anim_frame = 0.0f;

    // Shader program used to render the scene
    gl_obj active_shader = 0;

    gl_obj diffuse_shader = 0;
    gl_obj uv_shader = 0;
    gl_obj skinned_shader = 0;

    // Uniform locations (to send data to the shader each frame)

    gl_obj uniform_skin_xforms = 0; // Skinning matrix array
    gl_obj uniform_pvm = 0; // Projection-view-model transform matrix
    gl_obj uniform_cam_dir = 0; // Camera view direction vector

    // Color texture sampler. We call it albedo since it's the same number of
    // characters as "normal" and means the same thing.
    gl_obj uniform_sampler_albedo = 0;
    gl_obj uniform_sampler_normal = 0;
    gl_obj uniform_sampler_lightmap = 0;

    // Camera, misc. rendering state
    camera cam;
    bool cursor_lock = false; // For infinite camera panning

    // Wireframe mode toggle
    bool wireframe = false;
    // Backface culling toggle
    bool backface_cull = true;

    bool render_texcoords = false;
    bool render_skinning = false;

    // Set up a custom framebuffer. Returns whether it succeeded, you can also
    // check the [initialized] member.
    void init(GLFWwindow* window) noexcept;

    void update(GLFWwindow* window) noexcept;

    // Destroys the underlying OpenGL resources
    void destroy() noexcept;

    void bind() noexcept;
    void unbind() noexcept;

    void set_shader(gl_obj shader, bool force = false) noexcept;
};
