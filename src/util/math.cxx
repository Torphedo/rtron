#include "math.hxx"
#include <glm/ext/matrix_transform.hpp>

glm::mat4 rotation_between(glm::vec3 source, glm::vec3 target) {

    const float rotation_mag = acos(glm::dot(source, target));
    glm::vec3 rotation_axis = glm::cross(source, target);
    if (glm::length(rotation_axis) == 0) {
        rotation_axis = source;
    }

    return glm::rotate(glm::identity<glm::mat4>(), rotation_mag, rotation_axis);
}