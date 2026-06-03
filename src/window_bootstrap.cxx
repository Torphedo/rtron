/// @author Alex Ruffini
/// @author Torphedo
#include <glad/glad.h>
#include "window_bootstrap.hxx"
#include "action/input.hxx"
#include <common/gl/gl_debug.h>
#include <cstdio>

// GLFW only provides a callback for this, and the only way to communicate the
// new size back to the main program is via global variables.
int gl_width = 1920;
int gl_height = 1080;
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    gl_width = width;
    gl_height = height;
    glViewport(0, 0, width, height);
}

GLFWwindow* startUp(int width, int height, bool debug) {
    if(!glfwInit()) {
        printf("Failed to initialize GLFW3\n");
        return NULL;
    }
    // We want an OpenGL 3.3 Core context
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, debug);
    // glfwWindowHint(GLFW_SAMPLES, 4); // 4-sample MSAA

    // Create a window
    GLFWwindow* window = glfwCreateWindow(width, height, "RenderTron 9000", NULL, NULL);
    if(!window) {
        printf("Window or OpenGL context creation failed\n");
        return NULL;
    }
    // Start tracking input state
    action::set_glfw_callbacks(window);

    // Load OpenGL context
    glfwMakeContextCurrent(window);
    gladLoadGLLoader((GLADloadproc) glfwGetProcAddress);
    glfwSwapInterval(1); // Enable VSync
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    if (debug) {
        gl_debug_setup();
    }

    const GLFWvidmode* mode = glfwGetVideoMode(glfwGetPrimaryMonitor());
    gl_width = mode->width;
    gl_height = mode->height;
    glViewport(0, 0, gl_width, gl_height);
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    // glEnable(GL_MULTISAMPLE); // Enable MSAA

    return window;
}

