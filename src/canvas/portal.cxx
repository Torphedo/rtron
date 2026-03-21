#include "portal.hxx"
#include <cmath>

glm::mat4 calc_portal_xform(portal_endpoint source, portal_endpoint target) {
    const glm::vec3 rotation_axis = glm::normalize(glm::cross(source.normal, target.normal));
    const float rotation_mag = acos(glm::dot(source.normal, target.normal));

    glm::mat4 xform = glm::identity<glm::mat4>();
    // Move to the source portal
    xform = glm::translate(xform, source.pos);

    // Rotate to the source portal's orientation
    xform = glm::rotate(xform, rotation_mag, rotation_axis);

    // Re-apply position relative to the target portal
    xform = glm::translate(xform, -target.pos);

    return xform;
}