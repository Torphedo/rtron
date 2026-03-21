const char* solid_frag = R"(
#version 330 core
out vec4 fragment_rgba;
uniform vec3 color;

void main() {
    fragment_rgba = vec4(color, 1.0);
}
)";
