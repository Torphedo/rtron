#pragma once
/// @author Alex Ruffini
/// @author Torphedo
#include <GLFW/glfw3.h>

extern int gl_width;
extern int gl_height;

/**
 * Starts GLFW & OpenGL, creates a new window
 * @param debug Whether to create a debug context with error reporting
 * @return Window pointer
 */
GLFWwindow* startUp(int width, int height, bool debug);
