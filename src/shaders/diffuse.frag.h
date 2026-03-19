const char* diffuse_frag = R"(
#version 330 core
out vec4 fragment_rgba;

in vec2 texcoord;
in vec3 normal;
uniform vec3 cam_dir;
uniform sampler2D albedo_texture;
uniform sampler2D normal_texture;

void main() {
    // vec4 color = vec4(1.0, 1.0, 1.0, 1.0);
    // vec4 color = vec4(texcoord, 0.0, 1.0);
    vec4 color = texture(albedo_texture, texcoord);
    // TODO: Do alpha blending here.
    if (color.a < 0.1) {
        discard;
    }

    vec3 normal_vec = normal;

    // Normal map is in the [0, 1] range, map it to [-1, 1]
    vec3 normal_sample = (texture(normal_texture, texcoord).rgb * 2.0) - 1.0;
    // Get the normal map vector relative to the Z axis
    normal_sample -= vec3(0.0, 0.0, 1.0);

    // normal_sample *= 2.0;
    normal_vec = normalize(normal_vec + normal_sample);

    const float ambient = 0.2f;
    float diffuse_factor = abs(dot(cam_dir, normal_vec)) + ambient;

    fragment_rgba = color * diffuse_factor;
}

)";