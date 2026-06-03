const char* fxaa_frag = R"(
#version 330 core
#extension GL_ARB_shading_language_420pack: require
out vec4 fragment_rgba;
layout(binding = 0) uniform sampler2D framebuffer;
layout(binding = 1) uniform sampler2D Zbuf;
uniform vec2 screenSize;

float rgb2luma(vec3 rgb){
    return sqrt(dot(rgb, vec3(0.299, 0.587, 0.114)));
}

vec3 getRGB(vec2 uv) {
    return texture(framebuffer, uv).rgb;
}

float getDepth(vec2 uv) {
    return texture(Zbuf, uv).r;
}

float getLuma(vec2 uv) {
    return rgb2luma(getRGB(uv));
}

vec2 uvDiff(vec2 uv, vec2 pixelDiff, vec2 step) {
    return uv + step * pixelDiff;
}

// Minimum brightness difference to be considered an edge
const float LUMA_EDGE_MIN = 0.1512;
const float LUMA_EDGE_MAX = 0.1250;

// Minimum difference in depth to be considered an edge
const float DEPTH_DIFF_EDGE = 0.0005;

// Minimum brightness to bother with AA
const float LUMA_MIN_AA = 0.0312;

const int UPLEFT = 0,   UP = 1,     UPRIGHT = 2;
const int LEFT = 3,     CENTER = 4, RIGHT = 5;
const int DOWNLEFT = 6, DOWN = 7,   DOWNRIGHT = 8;

int coordTo1D(int x, int y) {
    return x + 3 * y;
}

float calcVertical(float[9] lumas) {
    vec3 columnScore;
    for (int column = -1; column <= 1; column++) {
        int x = column + 1;
        int idx1 = coordTo1D(x, 0);
        int idx2 = coordTo1D(x, 1);
        int idx3 = coordTo1D(x, 2);

        float score = abs((lumas[idx1] - lumas[idx2]) - (lumas[idx2] - lumas[idx2]));
        columnScore[x] = score;
    }
    return dot(vec3(1, 2, 1), columnScore);
}

float calcHorizontal(float[9] lumas) {
    vec3 rowScore;
    for (int row = -1; row <= 1; row++) {
        int y = row + 1;
        int idx1 = coordTo1D(0, y);
        int idx2 = coordTo1D(1, y);
        int idx3 = coordTo1D(2, y);

        float score = abs((lumas[idx1] - lumas[idx2]) - (lumas[idx2] - lumas[idx2]));
        rowScore[y] = score;
    }
    return dot(vec3(1, 2, 1), rowScore);
}

void main() {
    vec2 uv = gl_FragCoord.xy / screenSize;
    vec2 step = vec2(1) / screenSize;

    if (gl_FragCoord.x / screenSize.x < 0.5) {
        fragment_rgba = vec4(getRGB(uv), 1);
        return;
    }

    float lumas[9];
    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            vec2 d = uvDiff(uv, vec2(x, y), step);
            int idx = coordTo1D(x + 1, y + 1);
            lumas[idx] = getLuma(d);
        }
    }

    vec3 colorCenter = getRGB(uv);
    float lumaCenter = rgb2luma(colorCenter);

    float lumaMax = max(lumas[CENTER], max(lumas[UP], max(lumas[DOWN], max(lumas[LEFT], lumas[RIGHT]))));
    float lumaMin = min(lumas[CENTER], min(lumas[UP], min(lumas[DOWN], min(lumas[LEFT], lumas[RIGHT]))));

    float lumaRange = lumaMax - lumaMin;

    bool tooDark = (lumaRange < LUMA_MIN_AA);
    bool notAnEdge = (lumaRange < lumaMax * LUMA_EDGE_MIN);
    if (tooDark || notAnEdge) {
        fragment_rgba = vec4(colorCenter, 1.0);
        // fragment_rgba = vec4(0.0, 0, 0, 1.0);
        return;
    }

    float horizontalScore = calcHorizontal(lumas);
    float verticalScore = calcVertical(lumas);
    bool horizontal = (horizontalScore >= verticalScore);

    if (horizontal) {
        fragment_rgba = vec4(1, 0, 0, 1);
    } else {
        fragment_rgba = vec4(0, 1, 0, 1);
    }
    ivec2 extents = ivec2(horizontal, !horizontal);

    vec3 color = vec3(0);
    for (int x = -extents.x; x <= 1; x++) {
        for (int y = -extents.y; y <= 1; y++) {
            vec2 d = uv + vec2(x, y) * step;
            color += getRGB(d);
        }
    }
    color /= 6;

    fragment_rgba = vec4(color.rgb, 1.0);
}
)";
