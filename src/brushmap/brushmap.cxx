#include <glad/glad.h>
#include "brushmap.hxx"
#include <glm/gtx/intersect.hpp>

#include "util/math.hxx"
#include <render_context.hxx>

void render_map(const brushmap& map, const camera& cam, render_context& ctx, glm::mat4 portal_xform, bool depthOnly) {
    if (map.brushes.empty()) {
        return;
    }

    gl_obj shader = (depthOnly) ? ctx.cube_depth_shader : ctx.cube_shader;

    // TODO: Brushes don't cast shadows because the shadow map proj/view xform is uploaded on the normal depth-only shader
    ScopedShader shaderBind(ctx, shader);
    ctx.upload_camera_state();
    for (const brushdef& brush : map.brushes) {
        assert(brush.type == BRUSH_RECT);
        const brush_material& mat = map.materials[brush.material_id];

        if (mat.type == MATERIAL_COLOR) {
            ctx.draw_cube(brush.origin, brush.extent, brush.rotation, mat.color);
        } else {
            glBindTextureUnit(0, mat.albedo);
            glBindTextureUnit(1, mat.normal);
            glBindTextureUnit(2, ctx.shadowmap_depth.depth_tex);

            ctx.draw_cube(brush.origin, brush.extent, brush.rotation, mat.color);
            glBindTextureUnit(0, 0);
        }
    }
    glBindVertexArray(0);
    glUseProgram(0);
}

bool point_in_brush(brushdef brush, glm::vec3 point) {
    assert(brush.type == BRUSH_RECT && "This code needs updating if there are new brush types!");
    // Give the point the opposite rotation so we can treat the brush as unrotated
    point = point * glm::inverse(brush.rotation);

    const glm::vec3 diff = glm::abs(point - brush.origin);
    brush.extent = abs(brush.extent); // This is fine because it's a copy

    if (diff.x > brush.extent.x) {
        return false;
    }
    if (diff.y > brush.extent.y) {
        return false;
    }
    if (diff.z > brush.extent.z) {
        return false;
    }

    return true;
}

bool brush_raycast(brushdef brush, glm::vec3 origin, glm::vec3 dir) {
    const float radius = glm::length(brush.extent);
    const float squared_radius = radius * radius;

    float intersect_distance = 0.0f;
    bool hit = glm::intersectRaySphere(origin, dir, brush.origin, squared_radius, intersect_distance);
    if (!hit) {
        return false; // Ray isn't even close to hitting
    }

    // I think starting at the negative diameter is wasteful, we should only
    // need start at 0. Probably the direction is backwards somewhere.
    const float diameter = radius * 2.0f;
    for (float dist = -diameter; dist < diameter; dist += 0.1f) {
        glm::vec3 point = origin + (dir * (intersect_distance + dist));
        if (point_in_brush(brush, point)) {
            return true;
        }
    }

    return false;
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