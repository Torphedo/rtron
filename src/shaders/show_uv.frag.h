const char* show_uv_frag = R"(
#version 330 core
out vec4 fragment_rgba;

in vec2 texcoord;

void main() {
    // fragment_rgba = vec4(texcoord, 0.0, 1.0);
    fragment_rgba = vec4(1.0, 1.0, 1.0, 1.0);
}
)";
