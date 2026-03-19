#include "../attributes.hxx"

const char* generic_vert =
TEXT_SHADER_DEFINE_ATTRIBUTES R"(
layout (location = ATTRIBUTE_POSITION) in vec3 a_pos;
layout (location = ATTRIBUTE_TEXCOORD) in vec2 a_texcoord;
layout (location = ATTRIBUTE_NORMAL) in vec3 a_normal;

uniform mat4 pvm;
out vec2 texcoord;
out vec3 normal;

void main() {
    gl_Position = pvm * vec4(a_pos, 1.0);

    normal = a_normal;
    texcoord = a_texcoord;
}
)";
