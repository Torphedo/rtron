#pragma once
#include <list>

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <common/int.h>
#include "rtron_opengl.hxx"

typedef struct {
    bool has_uvs;
    s32 vert_count;
    s32 idx_count;

    u16* indices;
    glm::vec3* positions;
    glm::vec2* texcoords;
    glm::vec3* normals;
}parsed_obj;

/// Load a model from an OBJ file
/// @param text Loaded OBJ text data
/// @return The loaded model
parsed_obj obj_load(const char* text);

/// Load a model from a GLTF/GLB file
/// @param path The path of the file on disk
/// @param out The vector of meshes to initialize from the file
/// @param out_instances The vector of mesh instances to initialize from the file
/// @param ctx The rendering context to load textures into
/// @return Whether the loading succeeded
bool load_mesh_from_gltf(const char* path, std::list<rtron::mesh>& out, std::vector<rtron::mesh_instance>& out_instances, render_context& ctx);