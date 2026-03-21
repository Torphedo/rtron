const char* box_vert = R"(
#version 330 core
uniform mat4 pvm;

vec3 cubeVertex(int i) {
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
    return positions[indices[i]];
}

void main() {
    gl_Position = pvm * vec4(cubeVertex(gl_VertexID), 1.0);
}
)";
