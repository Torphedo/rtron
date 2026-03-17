const char* outline_frag = R"(
#version 330 core
out vec4 fragment_rgba;

in vec2 texcoord;
in vec3 normal;
uniform sampler2D albedo_texture;
uniform sampler2D normal_texture;

void main() {
    fragment_rgba = vec4(0.0, 1.0, 0.0, 1.0);
}

)";