const char *box_vert = R"(
#version 330 core
uniform mat4 pvm;

struct Vertex {
    vec3 pos;
    vec3 normal;
};

const Vertex verts[24] = Vertex[](
    Vertex(vec3(+0.5,+0.5,+0.5), vec3(0,0,1)), // +Z
    Vertex(vec3(-0.5,+0.5,+0.5), vec3(0,0,1)),
    Vertex(vec3(+0.5,-0.5,+0.5), vec3(0,0,1)),
    Vertex(vec3(-0.5,-0.5,+0.5), vec3(0,0,1)),
    Vertex(vec3(+0.5,+0.5,-0.5), vec3(0,0,-1)), // -Z
    Vertex(vec3(-0.5,+0.5,-0.5), vec3(0,0,-1)),
    Vertex(vec3(+0.5,-0.5,-0.5), vec3(0,0,-1)),
    Vertex(vec3(-0.5,-0.5,-0.5), vec3(0,0,-1)),
    Vertex(vec3(+0.5,+0.5,+0.5), vec3(1,0,0)), // +X
    Vertex(vec3(+0.5,+0.5,-0.5), vec3(1,0,0)),
    Vertex(vec3(+0.5,-0.5,+0.5), vec3(1,0,0)),
    Vertex(vec3(+0.5,-0.5,-0.5), vec3(1,0,0)),
    Vertex(vec3(-0.5,+0.5,+0.5), vec3(-1,0,0)), // -X
    Vertex(vec3(-0.5,+0.5,-0.5), vec3(-1,0,0)),
    Vertex(vec3(-0.5,-0.5,+0.5), vec3(-1,0,0)),
    Vertex(vec3(-0.5,-0.5,-0.5), vec3(-1,0,0)),
    Vertex(vec3(+0.5,+0.5,+0.5), vec3(0,1,0)), // +Y
    Vertex(vec3(-0.5,+0.5,+0.5), vec3(0,1,0)),
    Vertex(vec3(+0.5,+0.5,-0.5), vec3(0,1,0)),
    Vertex(vec3(-0.5,+0.5,-0.5), vec3(0,1,0)),
    Vertex(vec3(+0.5,-0.5,+0.5), vec3(0,-1,0)), // -Y
    Vertex(vec3(-0.5,-0.5,+0.5), vec3(0,-1,0)),
    Vertex(vec3(+0.5,-0.5,-0.5), vec3(0,-1,0)),
    Vertex(vec3(-0.5,-0.5,-0.5), vec3(0,-1,0))
);

const int indices[36] = int[](
    1,3,0,2,0,3,       // +Z
    4,6,5,7,5,6,       // -Z
    11,9,10,8,10,9,    // +X
    12,13,14,15,14,13, // -X
    19,17,18,16,18,17, // +Y
    20,21,22,23,22,21  // -Y
);

vec3 cubePos(int i) {
    return verts[indices[i]].pos;
}

vec3 cubeNormal(int i) {
    return verts[indices[i]].normal;
}

out vec3 normal;
out vec2 uv;
void main() {
    vec3 pos = cubePos(gl_VertexID);
    gl_Position = pvm * vec4(pos, 1.0);

    normal = cubeNormal(gl_VertexID);

    // TODO: Make UVs dependent on normal in some way so it looks right on all axes
    // TODO: Add bitangents and/or TBN matrix for normal mapping
    uv = pos.xy + 0.5;
}
)";
