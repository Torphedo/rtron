#include "math.hxx"
#include "glm/ext/matrix_clip_space.hpp"
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtx/intersect.hpp>
#include <common/int.h>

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

typedef struct {
    glm::vec4 vec[8];
}FrustumCorners;

FrustumCorners frustum_corners(glm::mat4 proj_view) {
    const glm::mat4 inv = glm::inverse(proj_view);

    FrustumCorners corners = {};
    u32 pos = 0;
    for (u32 x = 0; x < 2; x++) {
        for (u32 y = 0; y < 2; y++) {
            for (u32 z = 0; z < 2; z++) {
                const glm::vec4 corner = glm::vec4(x, y, z, 1.0f);
                const glm::vec4 ndc = (2.0f * corner) - glm::vec4(1.0f);
                const glm::vec4 invNDC = inv * ndc;
                const glm::vec4 point = invNDC / invNDC.w;

                corners.vec[pos++] = point;
            }
        }
    }

    return corners;
}

glm::vec3 frustum_center(glm::mat4 proj_view) {
    FrustumCorners c = frustum_corners(proj_view);

    glm::vec3 sum = glm::vec3();
    for (glm::vec4 corner : c.vec) {
        sum += corner;
    }
    const float count = ARRAY_SIZE(c.vec);
    const glm::vec3 avg = sum / count;
    return avg;
}

glm::mat4 ortho_frustum_bound(glm::mat4 proj_view, glm::mat4 light_view) {
    FrustumCorners c = frustum_corners(proj_view);

    float minX = std::numeric_limits<float>::max();
    float minY = std::numeric_limits<float>::max();
    float minZ = std::numeric_limits<float>::max();
    float maxX = std::numeric_limits<float>::lowest();
    float maxY = std::numeric_limits<float>::lowest();
    float maxZ = std::numeric_limits<float>::lowest();
    for (const auto& v : c.vec) {
        const auto trf = light_view * v;
        minX = std::min(minX, trf.x);
        maxX = std::max(maxX, trf.x);
        minY = std::min(minY, trf.y);
        maxY = std::max(maxY, trf.y);
        minZ = std::min(minZ, trf.z);
        maxZ = std::max(maxZ, trf.z);
    }

    const float mult = 10.0f;
    if (minZ < 0) {
        minZ *= mult;
    } else {
        minZ /= mult;
    }

    if (maxZ < 0) {
        maxZ /= mult;
    } else {
        maxZ *= mult;
    }

    const glm::mat4 proj = glm::ortho(minX, maxX, minY, maxY, minZ, maxZ);
    return proj;
}
