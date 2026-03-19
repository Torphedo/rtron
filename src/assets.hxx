#pragma once
#include <common/int.h>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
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
/// @param out_mesh The mesh to initialize from the file
/// @param ctx The rendering context to load textures into
/// @return Whether the loading succeeded
bool load_mesh_from_gltf(const char* path, rtron::mesh& out_mesh, render_context& ctx);
