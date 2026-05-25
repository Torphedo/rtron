#pragma once
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

// Find the rotation between 2 vectors
glm::mat4 rotation_between(glm::vec3 source, glm::vec3 target);

/// Find the nearest basis vector (axis) to a normalized direction vector
/// @param v A normalized direction vector
/// @return The closest basis vector
glm::vec3 nearest_axis(glm::vec3 v);

glm::vec3 frustum_center(glm::mat4 proj_view);

glm::mat4 ortho_frustum_bound(glm::mat4 proj_view, glm::mat4 light_view);
