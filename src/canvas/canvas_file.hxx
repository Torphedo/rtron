#pragma once
/// @brief On-disk structures for map data.

#include "canvas.hxx"
#include <string.h>

enum {
    FMAP_MAGIC = MAGIC('F', 'M', 'A', 'P'),
    FMAP_CURRENT_VERSION = 1,
    FMAP_CURRENT_BACK_COMPATIBILITY_VERSION = 1,
};

#define CANVAS_MAT_DEFAULT_TEXNAME "[no texture]"

struct canvas_mat_header {
    canvas_mat_type type = MATERIAL_INVALID;
    glm::vec3 color = {}; // For solid color materials

    canvas_filepath albedo_path = CANVAS_MAT_DEFAULT_TEXNAME;
    canvas_filepath normal_path = CANVAS_MAT_DEFAULT_TEXNAME;

    canvas_mat_header() = default;
    canvas_mat_header(const canvas_material& o) noexcept
        : type(o.type), color(o.color)
    {
        memcpy(albedo_path, o.albedo_path, sizeof(albedo_path));
        memcpy(normal_path, o.normal_path, sizeof(normal_path));
    }

    canvas_material to_runtime_material() const noexcept {
        canvas_material out;
        out.type = type;
        out.color = color;
        memcpy(out.albedo_path, albedo_path, sizeof(albedo_path));
        memcpy(out.normal_path, normal_path, sizeof(normal_path));
        return out;
    }
};

struct canvas_headerv1 {
    u32 magic = FMAP_MAGIC;
    u16 version = FMAP_CURRENT_VERSION;
    // A loader that supports this version can safely read this file.
    // So for example, if the version was v42 but this is v35, the file is
    // backwards compatible and a v35 loader can still use it.
    u16 oldest_compatible_version = FMAP_CURRENT_BACK_COMPATIBILITY_VERSION;
    u16 num_materials = 0;
    u16 num_brushes = 0;
    u16 num_portals = 0;

    u32 materials_offset = 0;
    u32 brushes_offset = 0;
    u32 portals_offset = 0;

    u8 pad[18] = {};

    u32 materials_size() const noexcept {
        return sizeof(canvas_mat_header) * num_materials;
    }

    u32 portals_size() const noexcept {
        return sizeof(portaldef) * num_portals;
    }

    u32 brushes_size() const noexcept {
        return sizeof(brushdef) * num_brushes;
    }
};
static_assert(sizeof(canvas_headerv1) == 0x30);

/// Save a map to a file
/// @param map The map to save
/// @param path PhysicsFS filepath of the map file
/// @return Whether the map was saved correctly
bool save_map(const canvas_map& map, const char* path);

/// Load a map from a file
/// @param path PhysicsFS filepath of the map file
/// @param mapOut Location to receive the map data
/// @return Whether the map was loaded correctly
bool load_map(const char* path, canvas_map& mapOut);