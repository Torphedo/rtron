const char* solid_frag = R"(
#version 330 core
out vec4 fragment_rgba;
uniform vec3 color;
uniform vec3 cam_dir;
uniform sampler2D albedo_texture;
uniform sampler2D normal_texture;

in vec3 normal;
in vec2 uv;

void main() {
    vec3 normal_vec = normal;
    vec3 final_color = color;
    if (length(color) == 0) {
        vec4 color_sample = texture(albedo_texture, uv);
        vec3 normal_sample = texture(normal_texture, uv).rgb * 2.0 - 1.0;
        vec3 normal_diff = vec3(0, 0, 1) - normal_sample;
        normal_vec += normal_diff;

        final_color = color_sample.xyz;
        // final_color = normal_diff.xyz;
    }

    float multiplier = abs(dot(normal_vec, cam_dir)) + 0.2;
    fragment_rgba = vec4(final_color * multiplier, 1.0);
}
)";
