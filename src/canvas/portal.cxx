#include "portal.hxx"
#include <util/math.hxx>

glm::mat4 calc_portal_xform(portal_endpoint source, portal_endpoint target) {
    glm::mat4 xform = glm::identity<glm::mat4>();
    // Move to the source portal
    xform = glm::translate(xform, source.pos);

    // Rotate to the source portal's orientation
    xform *= rotation_between(source.normal, target.normal);

    // Re-apply position relative to the target portal
    xform = glm::translate(xform, -target.pos);

    return xform;
}