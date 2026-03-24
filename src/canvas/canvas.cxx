#include <glad/glad.h>
#include "canvas.hxx"
#include <glm/gtx/intersect.hpp>

#include "util/math.hxx"
#include <render_context.hxx>

void render_map(const canvas_map& map, const camera& cam, render_context& ctx, glm::mat4 portal_xform) {
    for (const brushdef& brush : map.brushes) {
        assert(brush.type == BRUSH_RECT);
        const canvas_material& mat = map.materials[brush.material_id];

        const glm::mat4 proj_view = cam.proj_view();
        if (mat.type == MATERIAL_COLOR) {
            ctx.draw_cube(brush.origin, brush.extent, mat.color, proj_view * portal_xform);
        } else {
            assert(false && "Unsupported material!");
        }

        glBindVertexArray(0);
        glUseProgram(0);
    }
}

bool portal_raycast(const portaldef& p, glm::vec3 &origin, glm::vec3 &dir, glm::vec3 &end_out) {
    const auto& source = p.source;
    const auto& target = p.target;

    float distance = 0.0f;
    bool hit = glm::intersectRayPlane(origin, dir, source.pos, source.normal, distance);

    if (!hit) {
        // Try again until a hit or we run out of portals to try
        return false;
    }

    const glm::vec3 hit_point = origin + dir * distance;
    glm::mat4 rot_to_source = rotation_between(source.normal, glm::vec3(0, 0, 1));

    // Get the 2D distance along the plane
    glm::vec4 distance2d = glm::vec4(hit_point - source.pos, 1.0f);
    distance2d = rot_to_source * distance2d;
    assert(distance2d.z == 0);

    if (distance2d.x > p.extent.x || distance2d.y > p.extent.y) {
        // It hit the infinite 2D plane, but not the portal itself
        return false;
    }

    // Hit!
    end_out = hit_point;

    // Rotate to the exit's orientation
    glm::mat4 rot_to_target = rotation_between(source.normal, target.normal);

    const glm::vec3 target_origin = glm::vec3(rot_to_target * distance2d) + target.pos;
    const glm::vec3 target_dir = rot_to_target * glm::vec4(dir, 1.0f);

    origin = target_origin;
    dir = target_dir;
    return true;
}

bool canvas_map::RayIterator::next_segment(glm::vec3 &origin_out, glm::vec3 &end_out) {
    if (portal_idx >= map.portals.size()) {
        return false;
    }
    const glm::vec3 old_origin = origin;
    const portaldef p = map.portals[portal_idx++];

    // This automatically updates our origin & direction to start at the exit
    bool hit = portal_raycast(p, origin, direction, end_out);
    if (!hit) {
        return false;
    }

    // The caller needs to know where the ray started
    origin_out = old_origin;
    return true;
}