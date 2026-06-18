cmake_minimum_required(VERSION 3.16)
project(rtron)

set(CMAKE_CXX_STANDARD 17)
# Emit a compile_commands.json for use with clangd in LSPs
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE INTERNAL "")

# Put all binaries we'll need to distribute in 1 folder
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Force shared libraries to load from a relative path instead of hardcoding
# their path on my computer (why is this the default?)
set(CMAKE_SKIP_BUILD_RPATH FALSE)
set(CMAKE_BUILD_RPATH_USE_ORIGIN TRUE)
set(CMAKE_INSTALL_RPATH "$ORIGIN")
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH FALSE)

include_directories(src lib lib/glm lib/glad/include lib/cgltf)

set(GLFW_BUILD_DOCS FALSE)
set(GLFW_LIBRARY_TYPE "SHARED")
add_subdirectory(lib/glfw)

# Build PhysicsFS without docs, to reduce build time.
set(PHYSFS_BUILD_DOCS FALSE)
set(PHYSFS_BUILD_STATIC FALSE)
set(PHYSFS_BUILD_TEST FALSE)
set(PHYSFS_DISABLE_INSTALL FALSE)

# Disable everything but zip and 7z support. This saves ~12KiB.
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

add_library(basisu_transcoder SHARED
    lib/basis_universal/transcoder/basisu_transcoder.cpp
    lib/basis_universal/zstd/zstddeclib.c
)
target_include_directories(basisu_transcoder PUBLIC lib/basis_universal)
# Removing all these formats saves ~600KB binary size at time of writing
target_compile_definitions(basisu_transcoder PRIVATE
    BASISD_SUPPORT_DXT1=0
    BASISD_SUPPORT_DXT5A=0
    BASISD_SUPPORT_FXT1=0
    BASISD_SUPPORT_ASTC=0
    BASISD_SUPPORT_PVRTC1=0
    BASISD_SUPPORT_PVRTC2=0
    BASISD_SUPPORT_ETC2_EAC_A8=0
    BASISD_SUPPORT_ATC=0
)

set(JPH_USE_DX12 OFF)
set(JPH_USE_MTL OFF)
set(JPH_USE_VK ON)
set(JPH_BUILD_SHARED_LIBS ON)
set(INTERPROCEDURAL_OPTIMIZATION OFF)
set(ENABLE_OBJECT_STREAM OFF)
set(DISABLE_CUSTOM_ALLOCATOR ON)
set(GENERATE_DEBUG_SYMBOLS OFF)
set(PROFILER_IN_DEBUG_AND_RELEASE OFF)
set(DEBUG_RENDERER_IN_DEBUG_AND_RELEASE ON)
set(ENABLE_INSTALL OFF)
set(CPP_RTTI_ENABLED ON)
add_subdirectory(lib/JoltPhysics/Build)
target_compile_definitions(Jolt PUBLIC JPH_NO_FORCE_INLINE)

add_library(cgltf SHARED lib/cgltf.c)
add_library(stb SHARED lib/stb.c)

add_executable(rtron
    src/main.cxx
    src/window_bootstrap.cxx
    src/assets.cxx
    src/textures.cxx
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
    src/util/wavefront.cxx
    src/util/cgltf_physfs.c
    src/util/glUtil.c

    src/action/action.cxx
    src/action/input.cxx

    src/physics/JoltDebugRendererGL.cxx

    lib/glad/src/glad.c
)

target_link_libraries(rtron PRIVATE glm glfw bobtail cgltf stb physfs-shared basisu_transcoder Jolt::Jolt)
target_compile_definitions(rtron PUBLIC GLM_ENABLE_EXPERIMENTAL GLM_FORCE_SSE2 GLM_FORCE_AVX)
target_include_directories(rtron PRIVATE lib/basis_universal/)

# Make our executable always use relative shared library paths
set_target_properties(rtron PROPERTIES
    BUILD_RPATH "$ORIGIN"
    INSTALL_RPATH "$ORIGIN"
)
