#pragma once
#include <glm/glm.hpp>

int edge_func(glm::vec3 v0, glm::vec3 v1, glm::ivec2 p) {
    // This can be done with a 3x3 matrix determinant
    return (p.x - v0.x) * (v1.y - v0.y) - (p.y - v0.y) * (v1.x - v0.x);
}

void edge_signs(glm::vec3 v0, glm::vec3 v1, glm::vec3 v2, glm::ivec2 p, int& e01, int& e12, int& e20) {
    e01 = edge_func(v0, v1, p);
    e12 = edge_func(v1, v2, p);
    e20 = edge_func(v2, v0, p);
}

bool point_in_triangle(glm::vec3 v0, glm::vec3 v1, glm::vec3 v2, glm::ivec2 p) {
    int e01, e12, e20;
    edge_signs(v0, v1, v2, p, e01, e12, e20);
    return (e01 <= 0) && (e12 <= 0) && (e20 <= 0);
}

glm::vec3 barycentric_coords(glm::vec3 v0, glm::vec3 v1, glm::vec3 v2, glm::ivec2 p) {
    int e01, e12, e20;
    edge_signs(v0, v1, v2, p, e01, e12, e20);

    const glm::vec3 coords = glm::vec3(e12, e20, e01);
    return coords / float(edge_func(v1, v2, v0));
}
