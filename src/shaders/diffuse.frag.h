const char* diffuse_frag = R"(
#version 330 core
out vec4 fragment_rgba;

in VS_OUT {
    vec2 texcoord;
    vec3 normal;
    mat3 TBN;
}fs_in;
uniform vec3 cam_dir;
uniform sampler2D albedo_texture;
uniform sampler2D normal_texture;

void main() {
    vec4 color = texture(albedo_texture, fs_in.texcoord);
    // TODO: Do alpha blending here.
    if (color.a < 0.1) {
        discard;
    }

    // Normal map is in the [0, 1] range, map it to [-1, 1]
    vec3 normal_sample = (texture(normal_texture, fs_in.texcoord).rgb * 2.0) - 1.0;
    vec3 normal_vec = normalize(fs_in.TBN * normal_sample);

    const float ambient = 0.2f;
    float diffuse_factor = abs(dot(cam_dir, normal_vec)) + ambient;

    fragment_rgba = color * diffuse_factor;
}
)";