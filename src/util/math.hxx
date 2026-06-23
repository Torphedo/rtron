#pragma once
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <common/int.h>

// Find the rotation between 2 vectors
glm::mat4 rotation_between(glm::vec3 source, glm::vec3 target);

/// Find the nearest basis vector (axis) to a normalized direction vector
/// @param v A normalized direction vector
/// @return The closest basis vector
glm::vec3 nearest_axis(glm::vec3 v);

glm::vec3 frustum_center(glm::mat4 proj_view);

/// Create an orthographic projection that contains an entire perspective frustum
glm::mat4 ortho_frustum_bound(glm::mat4 proj_view, glm::mat4 light_view);

void calc_frustum_planes(glm::mat4 m, glm::vec4 dest[6]);

struct AABB {
    glm::vec3 min = glm::vec3(+INFINITY);
    glm::vec3 max = glm::vec3(-INFINITY);

    glm::vec3 center() const;
};

AABB aabbFromVertices(const void* data, u8 vertSize, u32 dataSize);

bool aabbFrustum(AABB aabb, glm::vec4 planes[6]);
