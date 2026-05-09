#include "../attributes.hxx"

const char* skinning_vert =
TEXT_SHADER_DEFINE_ATTRIBUTES R"(
layout (location = ATTRIBUTE_POSITION) in vec3 a_pos;
layout (location = ATTRIBUTE_TEXCOORD) in vec2 a_texcoord;
layout (location = ATTRIBUTE_NORMAL) in vec3 a_normal;
layout (location = ATTRIBUTE_TANGENT) in vec3 a_tangent;
layout (location = ATTRIBUTE_WEIGHT) in vec4 a_weights;
layout (location = ATTRIBUTE_JOINT) in vec4 a_joints;

uniform mat4 pvm;
uniform mat4 skin_xforms[256];

out VS_OUT {
    vec2 texcoord;
    vec3 normal;
    mat3 TBN;
}vs_out;

void main() {
    vec4 total_pos = vec4(a_pos, 1.0);

    if (length(a_weights) == 0) {
        total_pos = vec4(0);
        for(int i = 0 ; i < 4 ; i++) {
            vec4 local_pos = skin_xforms[int(a_joints[i])] * vec4(a_pos, 1.0f);
            total_pos += (local_pos * a_weights[i]);
        }
        total_pos.w = 1.0;
    }

    gl_Position = pvm * total_pos;

    vs_out.normal = a_normal;
    vs_out.texcoord = a_texcoord;

    vec3 bitangent = cross(a_normal, a_tangent);
    vs_out.TBN = (mat3(a_tangent, bitangent, a_normal));
}
)";
