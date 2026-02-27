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

int main() {
    // Starting GLFW
    GLFWwindow* window = startUp(gl_width, gl_height);
    if (!window) {
        printf("Setup failed\n");
        return 1;
    }

    unsigned int frame_num = 0;

    render_context ctx;
    ctx.init(window);
    if (!ctx.initialized) {
        LOG_MSG(error, "Failed to initialize rendering context!\n");
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    vertex_buffer vbuf;
    vbuf.setup();
    vbuf.upload_vertex_buf(obj.positions, sizeof(positions));
    vbuf.attributes[ATTRIBUTE_POSITION] = {
        .type = DATA_TYPE_FLOAT,
        .components = 3,
        .exists = true,
    };
    vbuf.apply_attributes();

    rtron::mesh mesh;
    mesh.idxbufs.emplace_back(indices, ARRAY_SIZE(indices));
    mesh.gl_vertbufs.push_back(vbuf);

    rtron::mesh_instance inst(mesh);
    glfwSwapInterval(1);

    while (!glfwWindowShouldClose(window)) {
        action::input_begin_frame(window);

        char title[256] = {0};
        sprintf(title, "rtron [%ux%u]", gl_width, gl_height);
        glfwSetWindowTitle(window, title);

        frame_num++;
        ctx.update(window);

        ctx.bind();
        inst.render(ctx);
        ctx.unbind();

        glfwSwapBuffers(window);
        glfwPollEvents();
        action::input_end_frame();
    }

exit:
    ctx.destroy();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
