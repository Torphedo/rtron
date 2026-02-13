/// @author Alex Ruffini
/// @author Alex Hiatt
#include <cstdio>
#include <vector>

#include <glm/glm.hpp>

#include "window_bootstrap.hxx"
#include "sw_framebuffer.hxx"
#include "assets.hxx"
#include "simple_render.hxx"

glm::vec3 positions[] = {
    glm::vec3(0.3, 0.3, 0),
    glm::vec3(0.2, 0.2, 0),
    glm::vec3(0.5, 0.2, 0),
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
    // Dimensions for the software renderer (might vary from window size)
    const int sw_width = gl_width;
    const int sw_height = gl_height;

    // Starting GLFW
    GLFWwindow* window = startUp(sw_width, sw_height);
    if (window == nullptr) {
        printf("Setup failed\n");
        return 1;
    }

    // This scope forces the software framebuffer to be destroyed before GLFW
    // terminates & destroys the OpenGL context, so the resources can be
    // deleted correctly.
    {
        // Allocate framebuffer & set up for blitting
        std::vector<u8> framebuffer(sw_width * sw_height * 4);
        sw_framebuffer fb = sw_framebuffer(framebuffer.data(), sw_width, sw_height);

        unsigned int frame_num = 0;
        while (!glfwWindowShouldClose(window)) {
            char title[256] = {0};
            sprintf(title, "Walrus [%ux%u]", gl_width, gl_height);
            glfwSetWindowTitle(window, title);

            frame_num++;
            // Copy new software-rendered frame to GPU to be rendered
            render(fb, obj);

            // Framebuffer blit needs viewport size to scale to window correctly
            fb.blit_and_display(gl_width, gl_height);

            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
