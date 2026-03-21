const char* plane_vert = R"(
#version 330 core
uniform mat4 pvm;
uniform vec3 cam_dir;
out vec3 normal;

vec3 planeVertex(int i) {
    const int indices[4] = int[](
        0, 1, 2, 3
    );
    const vec3 positions[4] = vec3[](
        vec3(+0.5, +0.5, 0),
        vec3(+0.5, -0.5, 0),
        vec3(-0.5, +0.5, 0),
        vec3(-0.5, -0.5, 0)
    );
    return positions[indices[i]];
}

void main() {
    gl_Position = pvm * vec4(planeVertex(gl_VertexID), 1.0);
    normal = cam_dir;
}
)";
