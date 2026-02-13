cmake_minimum_required(VERSION 3.16)
project(Walrus)

set(CMAKE_CXX_STANDARD 17)
# Emit a compile_commands.json for use with clangd in LSPs
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE INTERNAL "")
include_directories("lib/glfw/include" "lib/glm" "lib/glad/include")
add_subdirectory(lib/glfw)
add_subdirectory(lib/glm)
add_subdirectory(lib/bobtail)

add_executable(Walrus
    src/sw_framebuffer.cxx
    src/window_bootstrap.cxx

    src/main.cxx
    src/simple_render.cxx
    src/assets.cxx

    lib/glad/src/glad.c
)

target_link_libraries(Walrus PRIVATE glm glfw bobtail)
