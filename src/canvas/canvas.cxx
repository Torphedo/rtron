#include <glad/glad.h>
#include "canvas.hxx"
#include <physfs.h>
#include <common/logging.h>

#include "canvas_file.hxx"
#include "util/scope_timer.hxx"

#include <render_context.hxx>

void render_map(const canvas_map& map, const camera& cam, render_context& ctx, glm::mat4 portal_xform) {
    for (const brushdef& brush : map.brushes) {
        assert(brush.type == BRUSH_RECT);
        const canvas_material& mat = map.materials[brush.material_id];

        const glm::mat4 proj_view = cam.proj_view();
        if (mat.type == MATERIAL_COLOR) {
            ctx.draw_cube(brush.origin, brush.extent, mat.color, proj_view * portal_xform);
        } else {
            assert(false && "Unsupported material!");
        }

        glBindVertexArray(0);
        glUseProgram(0);
    }
}
