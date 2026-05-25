#include "../attributes.hxx"

const char* generic_vert =
TEXT_SHADER_DEFINE_ATTRIBUTES R"(
layout (location = ATTRIBUTE_POSITION) in vec3 a_pos;
layout (location = ATTRIBUTE_TEXCOORD) in vec2 a_texcoord;
layout (location = ATTRIBUTE_NORMAL) in vec3 a_normal;
layout (location = ATTRIBUTE_TANGENT) in vec3 a_tangent;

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
    vec4 total_pos = vec4(a_pos, 1.0);
    mat4 pvm = projT * viewT * modelT;

    gl_Position = pvm * total_pos;
    vs_out.normal = a_normal;
    vs_out.texcoord = a_texcoord;
    vs_out.lightspace_pos = modelT * total_pos;
    vs_out.view_depth = abs((viewT * modelT * total_pos).z);

    vec3 bitangent = cross(a_normal, a_tangent);
    vs_out.TBN = mat3(a_tangent, bitangent, a_normal);
}
)";
