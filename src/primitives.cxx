#include "primitives.hxx"

#include <glm/ext/matrix_transform.hpp>
#include <glad/glad.h>

#include <common/logging.h>
#include <common/gl/shader.h>

#include <shaders/box.vert.h>
#include <shaders/plane.vert.h>
#include <shaders/solid.frag.h>

void primitive_renderer::init() {
    glGenVertexArrays(1, &blank_vao);
    cube_shader = program_compile_src(box_vert, solid_frag);
    if (!shader_link_check(cube_shader)) {
        LOG_MSG(error, "Failed to compile solid box shader\n");
        return;
    }

    plane_shader = program_compile_src(plane_vert, solid_frag);
    if (!shader_link_check(plane_shader)) {
        LOG_MSG(error, "Failed to compile solid plane shader\n");
        return;
    }
}

void invoke_shader(gl_obj shader, gl_obj vao, glm::vec3 color, glm::mat4 pvm, u32 index_count) {
    glUseProgram(shader);
    const auto u_pvm = glGetUniformLocation(shader, "pvm");
    const auto u_color = glGetUniformLocation(shader, "color");

    glBindVertexArray(vao);
    glUniform3f(u_color, color.r, color.g, color.b);

    glUniformMatrix4fv(u_pvm, 1, GL_FALSE, (float*)&pvm);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, index_count);
}

void primitive_renderer::draw_cube(glm::vec3 origin, glm::vec3 extent, glm::vec3 color, glm::mat4 proj_view) const noexcept {
    glm::mat4 xform = glm::identity<glm::mat4>();
    xform = glm::translate(xform, origin);
    xform = glm::scale(xform, extent);
    glm::mat4 pvm = proj_view * xform;

    invoke_shader(cube_shader, blank_vao, glm::vec3(1, 0, 0), pvm, 14);
}

void primitive_renderer::draw_plane(glm::vec3 origin, glm::vec2 extent, glm::vec3 normal, glm::vec3 color, glm::mat4 proj_view) const noexcept {
    glm::mat4 xform = glm::identity<glm::mat4>();
    xform = glm::translate(xform, origin);
    xform = glm::scale(xform, glm::vec3(extent, 1.0f));

    const glm::vec3 source_normal = glm::vec3(0, 0, 1.0f);
    const glm::vec3 rotation_axis = glm::cross(source_normal, normal);
    const float rotation_mag = glm::dot(source_normal, normal);
    xform = glm::rotate(xform, rotation_mag, rotation_axis);

    glm::mat4 pvm = proj_view * xform;

    invoke_shader(plane_shader, blank_vao, glm::vec3(1, 0, 0), pvm, 4);
}