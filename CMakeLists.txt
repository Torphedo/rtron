cmake_minimum_required(VERSION 3.16)
project(rtron)

set(CMAKE_CXX_STANDARD 17)
# Emit a compile_commands.json for use with clangd in LSPs
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE INTERNAL "")
include_directories(src lib lib/glm lib/glad/include lib/cgltf)
add_subdirectory(lib/glfw)

set(BOBTAIL_OPENGL ON)
add_subdirectory(lib/bobtail)

add_library(cgltf STATIC lib/cgltf.c)
add_library(stb STATIC lib/stb.c)

add_executable(rtron
    src/main.cxx
    src/window_bootstrap.cxx
    src/assets.cxx
    src/rtron_opengl.cxx
    src/render_context.cxx

    src/canvas/canvas.cxx
    src/canvas/portal.cxx

    src/util/math.cxx
    src/util/camera.cxx
    src/util/scope_timer.cxx
    src/util/framebuffer.cxx

    src/action/action.cxx
    src/action/input.cxx

    lib/glad/src/glad.c
)

target_link_libraries(rtron PRIVATE glm glfw bobtail cgltf stb)
