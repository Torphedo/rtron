const char* box_vert = R"(
#version 330 core
uniform mat4 pvm;

vec3 cubeVertex(int i) {
    int v[36] = int[](
        2,1,0, 0,3,2,  // front
        4,5,6, 6,7,4,  // back
        0,4,7, 7,3,0,  // left
        6,5,1, 1,2,6,  // right
        6,2,3, 3,7,6,  // top
        0,1,5, 5,4,0   // bottom
    );

    vec3 positions[8] = vec3[](
        vec3(-0.5f,-0.5f,-0.5f),
        vec3( 0.5f,-0.5f,-0.5f),
        vec3( 0.5f, 0.5f,-0.5f),
        vec3(-0.5f, 0.5f,-0.5f),
        vec3(-0.5f,-0.5f, 0.5f),
        vec3( 0.5f,-0.5f, 0.5f),
        vec3( 0.5f, 0.5f, 0.5f),
        vec3(-0.5f, 0.5f, 0.5f)
    );

    return positions[v[i]];
}

void main() {
    gl_Position = pvm * vec4(cubeVertex(gl_VertexID), 1.0);
}
)";
