/// @author Alex Ruffini
/// @author Alex Hiatt
#include <cstdio>
#include <common/logging.h>

#include "alr_opengl.hxx"
#include "action/input.hxx"
#include "render_context.hxx"
#include "window_bootstrap.hxx"
#include "assets.hxx"

glm::vec3 positions[] = {
    glm::vec3(10.3, 10.3, 1),
    glm::vec3(200.2, 100.2, 1),
    glm::vec3(10.5, 100.2, 1),
};

u16 indices[] = {
    0, 1, 2,
};

parsed_obj obj = {
    .vert_count = ARRAY_SIZE(positions),
    .idx_count = ARRAY_SIZE(indices),
    .indices = indices,
    .positions = positions,
};

rtron::mesh mesh_from_parsed_obj(const parsed_obj& o) {
    rtron::vertex_buffer vbuf;
    vbuf.setup();
    vbuf.upload_vertex_buf(o.positions, sizeof(positions));
    vbuf.attributes[ATTRIBUTE_POSITION] = {
        .type = DATA_TYPE_FLOAT,
        .components = 3,
        .exists = true,
    };
    vbuf.apply_attributes();

    rtron::mesh mesh;
    mesh.idxbufs.emplace_back(o.indices, ARRAY_SIZE(o.indices));
    mesh.gl_vertbufs.push_back(vbuf);

    return mesh;
}

int main() {
    render_context ctx(gl_width, gl_height);
    if (!ctx.initialized) {
        LOG_MSG(error, "Failed to initialize rendering context!\n");
        return EXIT_FAILURE;
    }

    rtron::mesh mesh = mesh_from_parsed_obj(obj);
    rtron::mesh_instance inst(mesh);
    glfwSwapInterval(1);

    while (!glfwWindowShouldClose(ctx.window)) {
        action::input_begin_frame(ctx.window);

        char title[256] = {0};
        sprintf(title, "rtron [%ux%u]", gl_width, gl_height);
        glfwSetWindowTitle(ctx.window, title);

        ctx.update(ctx.window);

        ctx.bind();
        inst.render(ctx);
        ctx.unbind();

        glfwSwapBuffers(ctx.window);
        glfwPollEvents();
        action::input_end_frame();
    }

    return 0;
}
