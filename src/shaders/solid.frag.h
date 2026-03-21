const char* solid_frag = R"(
#version 330 core
out vec4 fragment_rgba;
uniform vec3 color;
uniform vec3 cam_dir;

in vec3 normal;

void main() {
    float multiplier = abs(dot(normal, cam_dir)) + 0.2;
    fragment_rgba = vec4(color * multiplier, 1.0);
}
)";
