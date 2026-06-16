const char* solid_frag = R"(
#version 330 core
#extension GL_ARB_shading_language_420pack: require
out vec4 fragment_rgba;
uniform vec3 color;
uniform vec3 cam_dir;
uniform vec3 lightdir;
layout(binding = 0) uniform sampler2D albedo_texture;
layout(binding = 1) uniform sampler2D normal_texture;

in vec3 normal;
in mat3 TBN;
in vec2 uv;

void main() {
    vec3 normal_vec = normal;
    vec3 final_color = color;

    // Textured objects will send black color.
    if (length(color) == 0) {
        final_color = texture(albedo_texture, uv).rgb;
        normal_vec = texture(normal_texture, uv).xyz * 2.0 - 1.0;
    }

    const float ambient = 0.5;
    vec3 final_normal = TBN * normal_vec;
    float multiplier = abs(dot(final_normal, lightdir)) + ambient;
    fragment_rgba = vec4(final_color * multiplier, 1.0);
}
)";
