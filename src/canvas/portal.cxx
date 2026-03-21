#include "portal.hxx"
#include <glad/glad.h>

#include <util/math.hxx>

void portal_start_stenciling() {
    glStencilFunc(GL_ALWAYS, 0xFF, 0xFF);
    glStencilOp(GL_ZERO, GL_REPLACE, GL_REPLACE);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
}

void portal_stop_stenciling() {
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
}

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
