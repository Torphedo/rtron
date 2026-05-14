const char* plane_vert = R"(
#version 330 core
uniform mat4 projT;
uniform mat4 viewT;
uniform mat4 modelT;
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
    gl_Position = projT * viewT * modelT * vec4(planeVertex(gl_VertexID), 1.0);
    normal = cam_dir;
}
)";
