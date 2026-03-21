#include "../attributes.hxx"

const char* outline_vert =
TEXT_SHADER_DEFINE_ATTRIBUTES R"(
layout (location = ATTRIBUTE_POSITION) in vec3 a_pos;
layout (location = ATTRIBUTE_NORMAL) in vec3 a_normal;

uniform mat4 pvm;

void main() {
    const float shellSize = 0.005;
    vec4 pos = vec4(a_pos + (a_normal * shellSize), 1.0);
    gl_Position = pvm * pos;
}
)";
