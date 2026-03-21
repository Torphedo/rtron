#include <glad/glad.h>
#include "canvas.hxx"

#include <render_context.hxx>

void init_map(canvas_map& map) {
}

void render_map(const canvas_map& map, const camera& cam, const render_context& ctx) {
    for (const brushdef& brush : map.brushes) {
        assert(brush.type == BRUSH_RECT);
        const canvas_material& mat = map.materials[brush.material_id];

        const glm::mat4 proj_view = cam.proj_view();
        if (mat.type == MATERIAL_COLOR) {
            ctx.primitives.draw_cube(brush.origin, brush.extent, mat.color, proj_view);
        } else {
            assert(false && "Unsupported material!");
        }

        glBindVertexArray(0);
        glUseProgram(0);
    }
}
