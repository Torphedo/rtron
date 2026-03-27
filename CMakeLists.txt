cmake_minimum_required(VERSION 3.16)
project(rtron)

set(CMAKE_CXX_STANDARD 17)
# Emit a compile_commands.json for use with clangd in LSPs
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE INTERNAL "")
include_directories(src lib lib/glm lib/glad/include lib/cgltf)

set(GLFW_BUILD_DOCS FALSE)
add_subdirectory(lib/glfw)

# Build PhysicsFS without docs, to reduce build time.
set(PHYSFS_BUILD_DOCS FALSE)
set(PHYSFS_BUILD_SHARED FALSE)
set(PHYSFS_BUILD_TEST FALSE)
set(PHYSFS_DISABLE_INSTALL FALSE)

# Disable everything but zip and 7z support. This saves 12KiB (ish).
set(PHYSFS_ARCHIVE_GRP FALSE)
set(PHYSFS_ARCHIVE_WAD FALSE)
set(PHYSFS_ARCHIVE_CSM FALSE)
set(PHYSFS_ARCHIVE_HOG FALSE)
set(PHYSFS_ARCHIVE_MVL FALSE)
set(PHYSFS_ARCHIVE_QPAK FALSE)
set(PHYSFS_ARCHIVE_SLB FALSE)
set(PHYSFS_ARCHIVE_VDF FALSE)
set(PHYSFS_ARCHIVE_ISO9660 FALSE)
add_subdirectory(lib/physfs)

set(BOBTAIL_OPENGL ON)
add_subdirectory(lib/bobtail)

add_library(cgltf STATIC lib/cgltf.c)
add_library(stb STATIC lib/stb.c)

add_executable(rtron
    src/main.cxx
    src/window_bootstrap.cxx
    src/assets.cxx
    src/rtron.cxx
    src/rtron_opengl.cxx
    src/render_context.cxx

    src/brushmap/brushmap.cxx
    src/brushmap/brushmap_file.cxx
    src/brushmap/portal.cxx

    src/util/math.cxx
    src/util/camera.cxx
    src/util/scope_timer.cxx
    src/util/framebuffer.cxx
    src/util/cgltf_physfs.c

    src/action/action.cxx
    src/action/input.cxx

    lib/glad/src/glad.c
)

target_link_libraries(rtron PRIVATE glm glfw bobtail cgltf stb physfs-static)
target_compile_definitions(rtron PUBLIC GLM_ENABLE_EXPERIMENTAL)
