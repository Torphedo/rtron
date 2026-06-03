const char* fullscreen_tri_vert = R"(
#version 330 core

// Taken from this article on rendering fullscreen triangles:
// https://wallisc.github.io/rendering/2021/04/18/Fullscreen-Pass.html
// The original forumula requires reversing the face culling, so I've swapped
// the components of the UV value to work with backface culling.
void main() {
	vec2 uv = vec2(gl_VertexID & 2, (gl_VertexID << 1) & 2);
    vec4 pos = vec4(uv * vec2(2, -2) + vec2(-1, 1), 1, 1);

    gl_Position = pos;
}
)";
