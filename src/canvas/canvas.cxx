#include <glad/glad.h>
#include "canvas.hxx"
#include <common/gl/shader.h>
#include <common/logging.h>

#include <render_context.hxx>

#include <shaders/box.vert.h>
#include <shaders/solid.frag.h>

void init_map(canvas_map& map) {
    glGenVertexArrays(1, &map.cube_vao);
    map.solid_box_shader = program_compile_src(box_vert, solid_frag);
    if (!shader_link_check(map.solid_box_shader)) {
        LOG_MSG(error, "Failed to compile solid box shader");
        return;
    }

    map.u_box_pvm = glGetUniformLocation(map.solid_box_shader, "pvm");
    map.u_box_color = glGetUniformLocation(map.solid_box_shader, "color");
}

void render_map(const canvas_map& map, const camera& cam, const render_context& ctx) {
    for (const brushdef& brush : map.brushes) {
        assert(brush.type == BRUSH_RECT);
        const canvas_material& mat = map.materials[brush.material_id];

        glm::mat4 xform = glm::identity<glm::mat4>();
        xform = glm::translate(xform, brush.origin);
        xform = glm::scale(xform, brush.extent * 0.5f);
        glm::mat4 pvm = cam.proj_view() * xform;

        if (mat.type == MATERIAL_COLOR) {
            // We draw with a blank VAO to invoke the vertex shader with no geometry.
            glUseProgram(map.solid_box_shader);
            glBindVertexArray(map.cube_vao);
            glUniform3f(map.u_box_color, mat.color.r, mat.color.g, mat.color.b);
            glUniformMatrix4fv(map.u_box_pvm, 1, GL_FALSE, (float*)&pvm);
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 14);
        } else {
            assert(false && "Unsupported material!");
        }

        glBindVertexArray(0);
        glUseProgram(0);
    }
}
