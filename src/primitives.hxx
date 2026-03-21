#pragma once
#include <common/int.h>

#include <glm/vec3.hpp>
#include <glm/mat4x4.hpp>

struct primitive_renderer {
    gl_obj blank_vao;
    gl_obj cube_shader;
    gl_obj plane_shader;

    void init();
    void draw_cube(glm::vec3 origin, glm::vec3 extent, glm::vec3 color, glm::mat4 proj_view) const noexcept;
    void draw_plane(glm::vec3 origin, glm::vec2 extent, glm::vec3 normal, glm::vec3 color, glm::mat4 proj_view) const noexcept;
};