#pragma once
#include <vector>
#include <common/int.h>
#include <glm/vec3.hpp>

#include <render_context.hxx>
#include <util/camera.hxx>
#include "portal.hxx"

typedef char shortpath_t[16];

enum brushtype : u8 {
    BRUSH_INVALID = 0,
    BRUSH_RECT,
};

struct brushdef {
    brushtype type = BRUSH_INVALID;

    glm::vec3 origin = {};
    // X/Y/Z radius.
    // For rectangles, the "radius" is the distance from center to one side.
    glm::vec3 extent = {1, 1, 1};
    u32 material_id = 0;
    glm::quat rotation = glm::identity<glm::quat>();

    brushdef() = default;
    explicit brushdef(brushtype type) : type(type) { }
};

enum brush_mat_type : u8 {
    MATERIAL_INVALID = 0,
    MATERIAL_TEXTURED,
    MATERIAL_COLOR,
};

struct brush_material {
    brush_mat_type type;
    glm::vec3 color; // For solid color materials

    shortpath_t albedo_path;
    shortpath_t normal_path;

    bool loaded; // Whether all relevant GPU resources have been loaded
    gl_obj albedo;
    gl_obj normal;
};

enum brush_light_type : u8 {
    LIGHT_INVALID = 0,
    LIGHT_POINT,
    LIGHT_CONE, // Spotlight
    // Light at an infinite distance (same direction and intensity everywhere in the world)
    LIGHT_SKY,
};

struct brush_light {
    brush_light_type type;
    // Light strength
    float intensity = 0;

    // Spotlight size, if applicable
    float radius = 1;

    glm::vec3 color = {};
    glm::vec3 pos = {};
    // Direction the light faces, if applicable
    glm::vec3 normal = glm::vec3(0, 0, 1);

};

// A brush-based map.
struct brushmap {
    std::vector<brush_material> materials;
    std::vector<brushdef> brushes;
    std::vector<portaldef> portals;
    std::vector<brush_light> lights;

    u32 selected_brush = 0;
};

void render_map(const brushmap& map, const camera& cam, render_context& ctx, glm::mat4 portal_xform, bool depthOnly);

// Check if a point lies within a brush
bool point_in_brush(brushdef brush, glm::vec3 point);

/// Check if a ray will hit a specific brush
/// @param brush The brush to check
/// @param origin The ray's origin
/// @param dir The ray's direction
/// @return Whether the ray hit
bool brush_raycast(brushdef brush, glm::vec3 origin, glm::vec3 dir);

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