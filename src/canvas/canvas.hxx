#pragma once
#include <vector>
#include <common/int.h>
#include <glm/vec3.hpp>
#include <glm/glm.hpp>

#include <render_context.hxx>
#include <util/camera.hxx>
#include "portal.hxx"

typedef char canvas_filepath[16];

enum brushtype : u8 {
    BRUSH_INVALID = 0,
    BRUSH_RECT,
};

struct brushdef {
    brushtype type;

    glm::vec3 origin = {};
    // X/Y/Z radius.
    // For rectangles, the "radius" is the distance from center to one side.
    glm::vec3 extent = {};
    u32 material_id = 0;
};

enum canvas_mat_type : u8 {
    MATERIAL_INVALID = 0,
    MATERIAL_TEXTURED,
    MATERIAL_COLOR,
};

struct canvas_material {
    canvas_mat_type type;
    glm::vec3 color; // For solid color materials

    canvas_filepath albedo_path;
    canvas_filepath normal_path;

    bool loaded; // Whether all relevant GPU resources have been loaded
    gl_obj albedo;
    gl_obj normal;
};

struct canvas_map {
    std::vector<canvas_material> materials;
    std::vector<brushdef> brushes;
    std::vector<portaldef> portals;
};

void render_map(const canvas_map& map, const camera& cam, render_context& ctx, glm::mat4 portal_xform);