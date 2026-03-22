#pragma once
/// @brief On-disk structures for map data.

#include "canvas.hxx"
#include <string.h>

enum {
    FMAP_MAGIC = MAGIC('F', 'M', 'A', 'P'),
    FMAP_CURRENT_VERSION = 1,
};

struct canvas_mat_header {
    canvas_mat_type type;
    glm::vec3 color; // For solid color materials

    canvas_filepath albedo_path;
    canvas_filepath normal_path;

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
    u16 num_materials = 0;
    u16 num_brushes = 0;
    u16 num_portals = 0;

    u32 materials_offset = 0;
    u32 brushes_offset = 0;
    u32 portals_offset = 0;

    u8 pad[8] = {};
};
static_assert(sizeof(canvas_headerv1) == 0x20);