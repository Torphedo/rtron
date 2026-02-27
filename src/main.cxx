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
    const int sw_width = gl_width;
    const int sw_height = gl_height;

    // Starting GLFW
    GLFWwindow* window = startUp(sw_width, sw_height);
    if (window == nullptr) {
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

    // Start tracking input state & using virtual cursor positions.
    glfwSetKeyCallback(window, action::update_key);
    glfwSetCursorPosCallback(window, action::update_cursor);
    glfwSetScrollCallback(window, action::update_scroll);
    glfwSetMouseButtonCallback(window, action::update_mouse_button);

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
        action::update_mods(window);
        action::update_gamepad();
        action::input_end_frame();
    }

exit:
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
