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

    class RayIterator {
        const canvas_map& map;
        bool done = false;
        u32 portal_idx = 0;
        glm::vec3 origin;
        glm::vec3 direction;
    public:
        RayIterator(const canvas_map& map, glm::vec3 origin, glm::vec3 direction)
            : map(map), origin(origin), direction(direction)
        {
        }
        bool next_segment(glm::vec3& origin_out, glm::vec3& end_out);
    };
};

void render_map(const canvas_map& map, const camera& cam, render_context& ctx, glm::mat4 portal_xform);

/// @brief Cast a ray at a portal
///
/// You should make a line segment using the intersection point, then use that
/// for all your raycasts. If the ray hit, you'll have to do another raycast
/// starting at the portal's exit. This function will automatically update your
/// ray's origin and direction if it hits a portal.
/// @param p The portal to raycast against
/// @param origin The ray's origin. This variable will be updated to the origin
///               of the next raycast (starting at the exit) if it hits the portal.
/// @param dir The ray's direction This variable will be updated to the
///            direction of the next raycast (starting at the exit) if it hits
///            the portal.
/// @param end_out The point where the ray hit the portal, if any.
/// @return Whether the ray hit the portal. If true, the output variables will
///         be set. Otherwise, they won't be changed.
bool portal_raycast(const portaldef& p, glm::vec3 &origin, glm::vec3 &dir, glm::vec3 &end_out);