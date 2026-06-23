#pragma once
#include <optional>
#include <GLFW/glfw3.h>
#include <common/int.h>

#include "util/camera.hxx"
#include "util/framebuffer.hxx"

static const double FRAMETIME_24FPS = 1.0 / 24.0;
static const u32 SHADOW_CASCADES = 3;

// In the GLSL "std140" layout, floats in arrays are padded to 16 bytes
struct UBOFloat {
    float val;
    float pad[3];
    float operator=(float newVal) {
        val = newVal;
        return val;
    }
    operator float() const {
        return val;
    }
};

struct StandardUniforms {
    glm::vec4 cam_dir;
    glm::vec4 lightpos;
    glm::vec4 lightdir;
    glm::mat4 lightxforms[int(SHADOW_CASCADES)];
    UBOFloat cascade_depths[int(SHADOW_CASCADES) + 1];
};

struct render_context {
    // Whether the viewport has been set up and can be rendered to.
    bool initialized = false;
    GLFWwindow* window = nullptr;
    framebuffer main_target;
    framebuffer shadowmap_depth;
    u32 shadowmap_size = 0;
    gl_obj blankNormalMap = 0;

    StandardUniforms uniforms = {};
    gl_obj ubo = 0;

    double one_frame_ago = 0.0;
    double two_frames_ago = 0.0;
    double delta_time = 0.0; // Measured in seconds

    u32 anim_id = 0;
    float anim_frame = 0.0f;

    std::vector<gl_obj> textures;

    // Shader program used to render the scene
    gl_obj active_shader = 0;

    // Other available shaders
    gl_obj outline_shader = 0;
    gl_obj diffuse_shader = 0;
    gl_obj depth_only_shader = 0;
    gl_obj uv_shader = 0;
    gl_obj fxaa_shader = 0;

    // Primitive rendering shaders
    gl_obj cube_shader;
    gl_obj plane_shader;
    gl_obj cube_depth_shader;
    gl_obj plane_depth_shader;
    gl_obj primitive_vao;

    // Uniform locations (to send data to the shader each frame)

    // 3D Transforms
    gl_obj uniform_skin_xforms = 0; // Skinning matrix array
    gl_obj uniform_proj = 0; // Projection matrix
    gl_obj uniform_view = 0;
    gl_obj uniform_model = 0;

    gl_obj uniform_color = 0;   // RGB color for untextured objects

    // Camera, misc. rendering state
    camera cam;
    bool cursor_lock = false; // For infinite camera panning
    glm::vec4 frustum_planes[6];

    // Wireframe mode toggle
    bool wireframe = false;

    /// Set up the rendering context. See @ref initialized for the result
    render_context(u32 width, u32 height) noexcept;

    // Destroys the underlying OpenGL resources
    ~render_context() noexcept;

    void update(GLFWwindow* window) noexcept;

    void bind() noexcept;
    void unbind() noexcept;

    // Upload the projection/view uniforms using current camera state
    void upload_camera_state() noexcept;

    void upload_ubo() noexcept;

    /// @brief Set a specific shader as active
    /// @param shader The shader to bind
    /// @param force Always rebind the shader, even if it's already supposed to be active
    void set_shader(gl_obj shader, bool force = false) noexcept;

    /// Draw a cube / rectangular prism
    /// @param xform The transform to apply
    /// @param color The solid color to render the primitive with
    void draw_cube(glm::mat4 xform, glm::vec3 color) noexcept;

    /// Draw a cube / rectangular prism
    /// @param origin The origin of the primitive
    /// @param extent The X/Y/Z scale to apply
    /// @param rot The rotation to apply
    /// @param color The solid color to render the primitive with
    void draw_cube(glm::vec3 origin, glm::vec3 extent, glm::quat rot, glm::vec3 color) noexcept;

    /// Draw a 2D plane
    /// @param origin The origin of the primitive
    /// @param extent The X/Y scale to apply
    /// @param normal The direction the plane should face
    /// @param color The solid color to render the primitive with
    void draw_plane(glm::vec3 origin, glm::vec2 extent, glm::vec3 normal, glm::vec3 color) noexcept;

    u32 add_texture(u32 id, gl_obj tex) {
        if (tex != 0) {
            if (id >= textures.size()) {
                textures.resize(id + 1);
            }
            textures[id] = tex;
            return id;
        }
        return 0;
    }

private:
    void invoke_primitive_shader(u32 index_mode, glm::vec3 color, glm::mat4 model, u32 index_count);
};

// Bind a shader on a render context until the end of a scope
class ScopedShader {
    render_context& ctx;
    gl_obj old_shader;
public:
    ScopedShader(render_context& ctx, gl_obj new_shader) : ctx(ctx) {
        old_shader = ctx.active_shader;
        ctx.set_shader(new_shader);
    }
    ~ScopedShader() {
        ctx.set_shader(old_shader);
    }
};
