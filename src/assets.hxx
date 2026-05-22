#pragma once
#include <list>

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <common/int.h>
#include "rtron_opengl.hxx"

/// Load a model from a GLTF/GLB file
/// @param path The path of the file on disk
/// @param out The vector of meshes to initialize from the file
/// @param out_instances The vector of mesh instances to initialize from the file
/// @param ctx The rendering context to load textures into
/// @return Whether the loading succeeded
bool load_mesh_from_gltf(const char* path, std::list<rtron::mesh>& out, std::vector<rtron::mesh_instance>& out_instances, render_context& ctx);

/// Load a texture from a buffer
/// @param data The image buffer
/// @param size The size of the image data
/// @param mime_hint A hint about the type of image data (like "image/png" or "image/jpeg")
/// @return The OpenGL texture ID, or 0 on failure
gl_obj load_texture_memory(const void* data, u32 size, const char* mime_hint = "", bool linearFilter = false);

/// Load a texture from a file
/// @param path The image's path in PhysicsFS
/// @return The OpenGL texture ID, or 0 on failure
gl_obj load_texture_physfs(const char* path, const char* mime_hint, bool linearFilter);