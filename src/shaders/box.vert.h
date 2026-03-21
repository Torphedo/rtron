const char* box_vert = R"(
#version 330 core
uniform mat4 pvm;

const int indices[14] = int[](
    3, 2, 6, 7, 4, 2, 0, 3, 1, 6, 5, 4, 1, 0
);
const vec3 positions[8] = vec3[](
    vec3(+0.5, +0.5, -0.5),
    vec3(-0.5, +0.5, -0.5),
    vec3(+0.5, -0.5, -0.5),
    vec3(-0.5, -0.5, -0.5),
    vec3(+0.5, +0.5, +0.5),
    vec3(-0.5, +0.5, +0.5),
    vec3(-0.5, -0.5, +0.5),
    vec3(+0.5, -0.5, +0.5)
);

const vec3 normals[8] = vec3[](
    vec3(+0.5, +0.5, -0.5),
    vec3(-0.5, +0.5, -0.5),
    vec3(+0.5, -0.5, -0.5),
    vec3(-0.5, -0.5, -0.5),
    vec3(+0.5, +0.5, +0.5),
    vec3(-0.5, +0.5, +0.5),
    vec3(-0.5, -0.5, +0.5),
    vec3(+0.5, -0.5, +0.5)
);

vec3 cubePos(int i) {
    return positions[indices[i]];
}

vec3 cubeNormal(int i) {
    return normalize(normals[indices[i]]);
}

out vec3 normal;

void main() {
    gl_Position = pvm * vec4(cubePos(gl_VertexID), 1.0);

    normal = cubeNormal(gl_VertexID);
}
)";
