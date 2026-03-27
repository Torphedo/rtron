const char* solid_frag = R"(
#version 330 core
out vec4 fragment_rgba;
uniform vec3 color;
uniform vec3 cam_dir;
uniform sampler2D albedo_texture;

in vec3 normal;
in vec2 uv;

void main() {
    float multiplier = abs(dot(normal, cam_dir)) + 0.2;
    vec3 final_color = color;
    if (length(color) == 0) {
        vec4 sample = texture(albedo_texture, uv);
        final_color = sample.xyz;
    }

    fragment_rgba = vec4(final_color * multiplier, 1.0);
}
)";
