// #define IMGUI_DEFINE_MATH_OPERATORS
// #include <imgui.h>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtc/round.hpp>

#include <common/gl/shader.h>

#include <common/logging.h>
#include "action/input.hxx"

#include "util/scope_timer.hxx"
#include "util/math.hxx"
#include "render_context.hxx"
#include "window_bootstrap.hxx"

// GLSL shaders
#include "shaders/generic.vert.h"
#include "shaders/diffuse.frag.h"
#include "shaders/show_uv.frag.h"
#include "shaders/outline.vert.h"
#include "shaders/outline.frag.h"
#include "shaders/box.vert.h"
#include "shaders/plane.vert.h"
#include "shaders/solid.frag.h"
#include "shaders/depth_only.frag.h"
#include "shaders/depth_only.vert.h"
#include "shaders/fullscreenTri.vert.h"
#include "shaders/antialias.frag.h"

using namespace action;

bool shader_compile_link(gl_obj& shader, const char* vsource, const char* fsource, const char* name) {
    shader = program_compile_src(vsource, fsource);
    if (!shader_link_check(shader)) {
        LOG_MSG(error, "Failed to compile %s shader!\n", name);
        return false;
    }
    return true;
}

render_context::render_context(u32 width, u32 height) noexcept {
    window = startUp(width, height, true);
    if (!window) {
        LOG_MSG(error, "Failed to set up %dx%d GLFW window!\n", width, height);
        return;
    }

    shadowmap_size = glm::roundPowerOfTwo(width);
    LOG_MSG(debug, "Framebuffer width = %d, using a shadow map size of %d\n", width, shadowmap_size);
    shadowmap_depth.setup(shadowmap_size * SHADOW_CASCADES, shadowmap_size, false);
    main_target.setup(width, height, true);

    glEnable(GL_BLEND);
    if (!shader_compile_link(diffuse_shader, generic_vert, diffuse_frag, "diffuse")) {
        return;
    }
    if (!shader_compile_link(depth_only_shader, depth_only_vert, depth_only_frag, "depth only")) {
        return;
    }
    if (!shader_compile_link(uv_shader, generic_vert, show_uv_frag, "UV")) {
        return;
    }
    if (!shader_compile_link(outline_shader, outline_vert, outline_frag, "outline")) {
        return;
    }
    if (!shader_compile_link(fxaa_shader, fullscreen_tri_vert, antialias_frag, "antialiasing")) {
        return;
    }

    glCreateVertexArrays(1, &primitive_vao);
    if (!shader_compile_link(cube_shader, box_vert, diffuse_frag, "solid box")) {
        return;
    }
    if (!shader_compile_link(plane_shader, plane_vert, solid_frag, "solid plane")) {
        return;
    }

    set_shader(diffuse_shader);

    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }
    initialized = true;
}

render_context::~render_context() noexcept {
    if (initialized) {
        shadowmap_depth.destroy();
        glDeleteProgram(diffuse_shader);
        glDeleteProgram(uv_shader);
        glfwTerminate();
        initialized = false;
    }
}

void render_context::update(GLFWwindow* window) noexcept {
    const scope_timer draw_timer("viewportUpdate");
    if (!initialized) {
        return;
    }

    // Resize framebuffer as needed
    if (gl_width != main_target.width || gl_height != main_target.height) {
        main_target.destroy();
        main_target.setup(gl_width, gl_height);
    }

    // Update delta time and our last 2 frame times
    delta_time = one_frame_ago - two_frames_ago;
    two_frames_ago = one_frame_ago;
    one_frame_ago = glfwGetTime();

    anim_frame += (delta_time / FRAMETIME_24FPS);

    glm::vec2 mouse_pos = action::input.cursor;

    // Allow infinite cursor movement when clicking to pan the camera
    if (action::input.get(MOUSE_LEFT)) {
        if (!cursor_lock) {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

            // Get non-accelerated input if possible
            if (glfwRawMouseMotionSupported()) {
                glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
            }
        }
        cursor_lock = true;
    }
    else if (cursor_lock) {
        // Disable when left click is released
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_FALSE);
        cursor_lock = false;
    }

    cam.update(delta_time);

    // TODO: Requires ImGui
#if 0
    visible = ImGui::Begin("Viewport");
    const float padding = ImGui::GetStyle().FramePadding.x * 2;

    // Need this ridiculous workaround to make sure options don't take up
    // like half the horizontal screen space
    const char *options[] = {"Orbit", "Minecraft", "Fly"};
    const char *label = "Camera Mode";
    const float combo_width = ImGui::CalcTextSize(options[1]).x * 1.5f + padding;
    ImGui::SetNextItemWidth(combo_width);

    camera_mode cur_mode = cam.mode;
    ImGui::Combo(label, (int *) &cur_mode, options, CAMERA_MODE_ENUM_MAX);
    if (cur_mode != cam.mode) {
        // We need to use the setter instead of overwriting directly to get
        // correct behaviour.
        cam.set_mode(cur_mode);
    }

    ImGui::SameLine();
    const char *move_speed_label = "Move Speed";
    ImGui::SetNextItemWidth(ImGui::CalcTextSize(move_speed_label).x + 20.0f + padding);
    ImGui::SliderFloat(move_speed_label, &cam.move_speed, 0.1f, 1000.0f);

    ImGui::SameLine();
    ImGui::SetNextItemWidth(ImGui::CharWidth(16) + padding);
    ImGui::InputU32("Animation ID", &anim_id);
    anim_id %= ALR_NUM_PLAYER_ANIMATIONS;
    ImGui::SameLine();
    ImGui::Text(" = %s", animation_names[anim_id]);

    ImGui::End();
#endif

}

void render_context::bind() noexcept {
    glUseProgram(active_shader);
}

void render_context::unbind() noexcept {
    glUseProgram(0);
}

void render_context::upload_camera_state() noexcept {
    scope_timer timer("uploadCameraState", true);
    const glm::mat4 projT = cam.proj_matrix();
    const glm::mat4 viewT = cam.view_matrix();
    const glm::vec3 facing = cam.facing();
    glUniformMatrix4fv(uniform_proj, 1, GL_FALSE, (float*)&projT);
    glUniformMatrix4fv(uniform_view, 1, GL_FALSE, (float*)&viewT);
    glUniform3f(uniform_cam_dir, facing.x, facing.y, facing.z);
}

void render_context::set_shader(gl_obj shader, bool force) noexcept {
    if (active_shader == shader && !force) {
        return; // Don't set up multiple times if we don't need to
    }

    active_shader = shader;

    glUseProgram(active_shader);
    uniform_skin_xforms = glGetUniformLocation(active_shader, "skin_xforms");
    uniform_proj = glGetUniformLocation(active_shader, "projT");
    uniform_view = glGetUniformLocation(active_shader, "viewT");
    uniform_model = glGetUniformLocation(active_shader, "modelT");
    uniform_cam_dir = glGetUniformLocation(active_shader, "cam_dir");
    uniform_color = glGetUniformLocation(active_shader, "color");
    uniform_lightpos = glGetUniformLocation(active_shader, "lightpos");
    uniform_lightdir = glGetUniformLocation(active_shader, "lightdir");
    uniform_lightxform = glGetUniformLocation(active_shader, "lightxforms");
    uniform_cascade_depths = glGetUniformLocation(active_shader, "cascade_depths");
}
void render_context::invoke_primitive_shader(gl_obj shader, u32 index_mode, glm::vec3 color, glm::mat4 model, u32 index_count) {
    set_shader(shader);
    upload_camera_state();

    // We render with a blank VAO, then the shader uses the vertex ID to render
    // hardcoded vertices for a specific primitive.
    glBindVertexArray(primitive_vao);
    glUniform3f(uniform_color, color.r, color.g, color.b);
    glUniform3f(uniform_lightdir, 0.70710, 0.70710, 0.70710);
    glUniformMatrix4fv(uniform_model, 1, GL_FALSE, (float*)&model);
    glDrawArrays(index_mode, 0, index_count);
}

void render_context::draw_cube(glm::mat4 xform, glm::vec3 color) noexcept {
    invoke_primitive_shader(cube_shader, GL_TRIANGLES, color, xform, 36);
}

void render_context::draw_cube(glm::vec3 origin, glm::vec3 extent, glm::quat rot, glm::vec3 color) noexcept {
    glm::mat4 xform = glm::identity<glm::mat4>();
    xform = glm::translate(xform, origin);
    xform = xform * glm::mat4(rot);
    xform = glm::scale(xform, extent);

    draw_cube(xform, color);
}

void render_context::draw_plane(glm::vec3 origin, glm::vec2 extent, glm::vec3 normal, glm::vec3 color) noexcept {
    glm::mat4 xform = glm::identity<glm::mat4>();
    xform = glm::translate(xform, origin);
    xform = glm::scale(xform, glm::vec3(extent, 1.0f));
    xform *= rotation_between(glm::vec3(1, 0, 0), normal);

    invoke_primitive_shader(plane_shader, GL_TRIANGLE_STRIP, color, xform, 4);
}
