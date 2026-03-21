#pragma once
#include <optional>
#include <GLFW/glfw3.h>
#include <common/int.h>

#include "util/camera.hxx"
#include "util/framebuffer.hxx"
#include "primitives.hxx"

static const double FRAMETIME_24FPS = 1.0 / 24.0;

struct render_context {
    // Whether the viewport has been set up and can be rendered to.
    bool initialized = false;
    GLFWwindow* window = nullptr;

    double one_frame_ago = 0.0;
    double two_frames_ago = 0.0;
    double delta_time = 0.0; // Measured in seconds

    u32 anim_id = 0;
    float anim_frame = 0.0f;

private:
    u32 cur_tex_id = 1;
public:
    std::unordered_map<u32, gl_obj> textures;
    primitive_renderer primitives;

    // Shader program used to render the scene
    gl_obj active_shader = 0;

    gl_obj outline_shader = 0;
    gl_obj diffuse_shader = 0;
    gl_obj uv_shader = 0;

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

    /// Set up the rendering context. See @ref initialized for the result
    render_context(u32 width, u32 height) noexcept;

    // Destroys the underlying OpenGL resources
    ~render_context() noexcept;

    void update(GLFWwindow* window) noexcept;

    void bind() noexcept;
    void unbind() noexcept;

    void set_shader(gl_obj shader, bool force = false) noexcept;

    u32 add_texture(gl_obj tex) {
        if (tex != 0) {
            const u32 id = cur_tex_id;
            textures[cur_tex_id++] = tex;
            return id;
        }
        return 0;
    }
};

struct ScopedShader {
    render_context& ctx;
    gl_obj old_shader;
    ScopedShader(render_context& ctx, gl_obj new_shader) : ctx(ctx) {
        old_shader = ctx.active_shader;
        ctx.set_shader(new_shader);
    }
    ~ScopedShader() {
        ctx.set_shader(old_shader);
    }
};
