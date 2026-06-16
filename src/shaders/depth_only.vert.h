#include "../attributes.hxx"

const char* depth_only_vert =
    TEXT_SHADER_DEFINE_ATTRIBUTES R"(
layout (location = ATTRIBUTE_POSITION) in vec3 a_pos;
layout (location = ATTRIBUTE_TEXCOORD) in vec2 a_texcoord;

uniform mat4 projT;
uniform mat4 viewT;
uniform mat4 modelT;

out VS_OUT {
    vec2 texcoord;
    vec3 normal;
    mat3 TBN;
    vec4 lightspace_pos;
    float view_depth;
}vs_out;

void main() {
    gl_Position = projT * viewT * modelT * vec4(a_pos, 1.0);
    vs_out.texcoord = a_texcoord;
}
)";
