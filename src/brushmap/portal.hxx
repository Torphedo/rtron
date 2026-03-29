#pragma once
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/ext/matrix_transform.hpp>

#include <common/int.h>

struct portal_endpoint {
    glm::vec3 pos = {};
    glm::vec3 normal = glm::vec3(1, 0, 0);
};

glm::mat4 calc_portal_xform(portal_endpoint source, portal_endpoint target);

// Definition of a portal
struct portaldef {
    // Where the portal can be seen in the world
    portal_endpoint source;
    // Where the other side of the portal should be
    portal_endpoint target;

    glm::vec2 extent = glm::vec2(1, 1); // Size of the plane
    // Move points from "source space" to "target space"
    glm::mat4 xform = glm::identity<glm::mat4>();

    portaldef() = default;
    portaldef(glm::vec3 entrance, glm::vec3 exit) {
        source.pos = entrance;
        target.pos = exit;
        xform = calc_portal_xform(source, target);
    }
};

// Disable color writes, and start writing 0xFF to the stencil buffer
void portal_start_stenciling();

// Enable color writes
void portal_stop_stenciling();