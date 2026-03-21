#pragma once
#include <vector>
#include <common/int.h>
#include <glm/vec3.hpp>
#include <glm/glm.hpp>

#include <render_context.hxx>
#include <util/camera.hxx>

typedef char canvas_filepath[16];

enum brushtype : u8 {
    BRUSH_RECT,
};

struct brushdef {
    brushtype type;

    glm::vec3 origin;
    // X/Y/Z radius.
    // For rectangles, the "radius" is the distance from center to one side.
    glm::vec3 extent;
    u32 material_id;
};

enum canvas_mat_type : u8 {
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
    u32 magic;
    u16 version;

    gl_obj cube_vao;

    gl_obj solid_box_shader;
    gl_obj u_box_pvm;
    gl_obj u_box_color;
    std::vector<canvas_material> materials;
    std::vector<brushdef> brushes;
};

void init_map(canvas_map& map);
void render_map(const canvas_map& map, const camera& cam, const render_context& ctx);
