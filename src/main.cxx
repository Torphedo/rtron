/// @author Alex Ruffini
/// @author Alex Hiatt
#include <cstdio>
#include <vector>

#include <glm/glm.hpp>

#include "window_bootstrap.hxx"
#include "assets.hxx"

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
    const int sw_width = gl_width;
    const int sw_height = gl_height;

    // Starting GLFW
    GLFWwindow* window = startUp(sw_width, sw_height);
    if (window == nullptr) {
        printf("Setup failed\n");
        return 1;
    }

    unsigned int frame_num = 0;
    while (!glfwWindowShouldClose(window)) {
        char title[256] = {0};
        sprintf(title, "rtron [%ux%u]", gl_width, gl_height);
        glfwSetWindowTitle(window, title);

        frame_num++;

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
