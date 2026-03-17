const char* diffuse_frag = R"(
#version 330 core
out vec4 fragment_rgba;

in vec2 texcoord;
in vec3 normal;
uniform sampler2D albedo_texture;
uniform sampler2D normal_texture;

void main() {
    vec4 color = texture(albedo_texture, texcoord);

    // TODO: Do alpha blending here. This is low-priority since most textures have BC1 1-bit alpha (except for a few normal maps).
    if (color.a < 0.1) {
        discard;
    }

    fragment_rgba = color;
}

)";