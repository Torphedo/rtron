#include "math.hxx"
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtx/intersect.hpp>

using namespace glm;

glm::mat4 rotation_between(glm::vec3 source, glm::vec3 target) {
    const float rotation_mag = acos(glm::dot(source, target));
    glm::vec3 rotation_axis = glm::cross(source, target);
    if (glm::length(rotation_axis) == 0) {
        rotation_axis = source;
    }

    return glm::rotate(glm::identity<glm::mat4>(), rotation_mag, rotation_axis);
}

glm::vec3 nearest_axis(glm::vec3 v) {
    const vec3 axes[3] = {vec3(1, 0, 0), vec3(0, 1, 0), vec3(0, 0, 1)};
    assert(abs(1.0f - length(v)) < 0.001f && "This function expects normalized vectors!");

    float best_angle = 0.0f;
    vec3 axis = vec3(1, 0, 0);

    for (int i = 0; i < 3; i++) {
        // In a normalized vector, each component equals the vector's dot
        // product with the unit vector for that axis.
        const float angle = v[i];
        if (abs(angle) > abs(best_angle)) {
            best_angle = angle;
            axis = axes[i];
            if (angle < 0) {
                axis = -axis;
            }
        }
    }

    return axis;
}