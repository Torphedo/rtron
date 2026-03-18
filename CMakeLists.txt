cmake_minimum_required(VERSION 3.16)
project(rtron)

set(CMAKE_CXX_STANDARD 17)
# Emit a compile_commands.json for use with clangd in LSPs
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE INTERNAL "")
include_directories("lib/glfw/include" "lib/glm" "lib/glad/include" "lib/cgltf")
add_subdirectory(lib/glfw)
add_subdirectory(lib/glm)

set(BOBTAIL_OPENGL ON)
add_subdirectory(lib/bobtail)

add_executable(rtron
    src/window_bootstrap.cxx

    src/main.cxx
    src/assets.cxx

    src/camera.cxx
    src/scope_timer.cxx
    src/rtron_opengl.cxx
    src/render_context.cxx
    src/framebuffer.cxx
    src/action/action.cxx
    src/action/input.cxx

    lib/glad/src/glad.c
)

target_link_libraries(rtron PRIVATE glm glfw bobtail)
