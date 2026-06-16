const char* plane_vert = R"(
#version 330 core
uniform mat4 projT;
uniform mat4 viewT;
uniform mat4 modelT;

out VS_OUT {
    vec2 texcoord;
    vec3 normal;
    mat3 TBN;
    vec4 lightspace_pos;
    float view_depth;
}vs_out;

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
    vs_out.normal = (modelT * vec4(0, 0, 1, 1)).xyz;
}
)";