const char* diffuse_frag = R"(
#version 330 core
#extension GL_ARB_shading_language_420pack: require
out vec4 fragment_rgba;
const float numCascades = 3;
const float orthoSize = 70.0;
uniform mat4 lightxforms[int(numCascades)];

in VS_OUT {
    vec2 texcoord;
    vec3 normal;
    mat3 TBN;
    vec4 lightspace_pos;
}fs_in;
uniform vec3 cam_dir;
uniform vec3 lightpos;
uniform vec3 lightdir;
uniform mat4 projT;


layout(binding = 0) uniform sampler2D albedo_texture;
layout(binding = 1) uniform sampler2D normal_texture;
layout(binding = 2) uniform sampler2D shadowmap;

vec3 calc_phong_coeff(vec3 k, vec3 surfNormal, float exponent) {
    float kAmbient = k.x;
    float kDiffuse = k.y;
    float kSpecular = k.z;

    // Do our actual calculations
    surfNormal = normalize(surfNormal);
    vec3 viewVec = -cam_dir;
    vec3 reflectVec = normalize(reflect(-lightdir, surfNormal));

    float ambient = kAmbient;
    float diffuse = kDiffuse * max(0, dot(surfNormal, lightdir));
    float specular = kSpecular * pow(max(0, dot(reflectVec, viewVec)), exponent);
    return vec3(ambient, diffuse, specular);
}

vec3 calc_phong_color(vec3 k, float exponent, vec3 surfNormal, vec3 acolor, vec3 ocolor, vec3 scolor) {
    mat3 colors = mat3(acolor, ocolor, scolor);
    vec3 coeff = calc_phong_coeff(k, surfNormal, exponent);

    // This is the vectorized equivalent of multiplying each color by its
    // coefficient and adding them
    return colors * coeff;
}

vec3 calc_phong(vec3 k, vec3 normal, vec3 color) {
    // Unpack uniforms
    float exponent = 4.0;
    vec3 acolor = color * k.x;
    vec3 dcolor = color * k.y;
    vec3 scolor = vec3(1, 1, 1) * k.z;

    // Do our actual calculations
    vec3 finalColor = calc_phong_color(k, exponent, normal, acolor, dcolor, scolor);
    return finalColor;
}

float calcShadow(vec4 lightspace_pos, vec3 normal, int idx) {
    vec3 projCoords = lightspace_pos.xyz / lightspace_pos.w;
    projCoords = (projCoords * 0.5) + 0.5;
    projCoords.x /= numCascades;
    projCoords.x += (idx / numCascades);

    float bias = max(0.02 * (1.0 - dot(normal, lightdir)), 0.002);
    float currentDepth = projCoords.z - bias;

    float res = 0;
    const float step = 3.5 / 10000;
    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            vec2 offset = vec2(x, y) * step;
            float depth = texture(shadowmap, projCoords.xy + offset).r;
            res += (currentDepth > depth) ? 1.0 : 0.0;
        }
    }
    res /= 9.0;
    return res;

}

float linearize_depth(float d) {
    float z_n = 2.0 * d - 1.0;
    float A = projT[2].z;
    float B = projT[3].z;
    return -(B / (-z_n - A));
}

void main() {
    vec4 color = texture(albedo_texture, fs_in.texcoord);
    // TODO: Do alpha blending here.
    if (color.a < 0.1) {
        discard;
    }

    // Normal map is in the [0, 1] range, map it to [-1, 1]
    vec3 normal_sample = (texture(normal_texture, fs_in.texcoord).rgb * 2.0) - 1.0;
    normal_sample.y = -normal_sample.y;
    vec3 normal = normalize(fs_in.TBN * normal_sample);

    vec3 coeff = vec3(0.6, 0.9, 0.5);

    const float zMaxCascade = orthoSize * 0.6;
    float linearDepth = linearize_depth(gl_FragCoord.z) / zMaxCascade;
    int mapIdx = min(int(linearDepth * numCascades), int(numCascades - 1));
    mapIdx = (int(numCascades) - 1) - mapIdx;
    mat4 light_xform = lightxforms[mapIdx];
    float shadow = calcShadow(light_xform * fs_in.lightspace_pos, normal, mapIdx);
    coeff.yz *= 1 - shadow;

    color.xyz = calc_phong(coeff, normal, color.xyz);
    fragment_rgba = color;
    // fragment_rgba = vec4(vec3(mapIdx / numCascades), 1.0);
    // fragment_rgba = vec4(vec3(linearDepth), 1.0);
}
)";
