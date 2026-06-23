const char* depth_only_frag = R"(
#version 330 core
#extension GL_ARB_shading_language_420pack: require
out vec4 fragment_rgba;
layout(binding = 0) uniform sampler2D albedo_texture;

in VS_OUT {
    vec2 texcoord;
    vec3 normal;
    mat3 TBN;
    vec4 lightspace_pos;
    float view_depth;
}fs_in;
void main() {
    vec4 color = texture(albedo_texture, fs_in.texcoord);
    // TODO: Do alpha blending here.
    if (color.a < 0.1) {
        discard;
    }

    fragment_rgba = vec4(vec3(1), 1.0);
}
)";
