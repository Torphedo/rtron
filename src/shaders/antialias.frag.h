const char* antialias_frag = R"(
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

// Minimum brightness to bother with AA
const float LUMA_MIN_AA = 0.0312;

const int SAMPLE_DIM = 3;
const int SAMPLE_AREA = SAMPLE_DIM * SAMPLE_DIM;

// Set to 1 to show vertical edges in red and horizontal ones in green
#define VISUALIZE_EDGE_DIR 0

// Set to 1 to show only blurred pixels
#define VISUALIZE_BLUR_ONLY 0

// Split the screen in half, only applying AA to the right side
#define TOGGLE_SPLIT 0

const int UPLEFT = 0,   UP = 1,     UPRIGHT = 2;
const int LEFT = 3,     CENTER = 4, RIGHT = 5;
const int DOWNLEFT = 6, DOWN = 7,   DOWNRIGHT = 8;

int coordTo1D(int x, int y) {
    return x + SAMPLE_DIM * y;
}

float calcVertical(float[9] lumas) {
    vec3 columnScore;
    for (int column = 0; column <= 2; column++) {
        int idx1 = coordTo1D(column, 0);
        int idx2 = coordTo1D(column, 1);
        int idx3 = coordTo1D(column, 2);

        float score = abs((lumas[idx1] - lumas[idx2]) - (lumas[idx2] - lumas[idx2]));
        columnScore[column] = score;
    }
    return dot(vec3(1, 2, 1), columnScore);
}

float calcHorizontal(float[9] lumas) {
    vec3 rowScore;
    for (int row = 0; row <= 2; row++) {
        int idx1 = coordTo1D(0, row);
        int idx2 = coordTo1D(1, row);
        int idx3 = coordTo1D(2, row);

        float score = abs((lumas[idx1] - lumas[idx2]) - (lumas[idx2] - lumas[idx2]));
        rowScore[row] = score;
    }
    return dot(vec3(1, 2, 1), rowScore);
}

void main() {
    vec2 uv = gl_FragCoord.xy / screenSize;
    vec2 pixelStep = vec2(1) / screenSize;

#if TOGGLE_SPLIT
    if (gl_FragCoord.x / screenSize.x < 0.5) {
        fragment_rgba = vec4(getRGB(uv), 1);
        return;
    }
#endif

    float lumas[SAMPLE_AREA];
    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            vec2 d = uvDiff(uv, vec2(x, y), pixelStep);
            int idx = coordTo1D(x + 1, y + 1);
            lumas[idx] = getLuma(d);
        }
    }

    vec3 colorCenter = getRGB(uv);
    float lumaCenter = rgb2luma(colorCenter);

    float lumaMax = lumas[CENTER];
    float lumaMin = lumas[CENTER];
    for (int i = 0; i < 9; i++) {
        lumaMax = max(lumaMax, lumas[i]);
        lumaMin = min(lumaMin, lumas[i]);
    }

    float lumaRange = lumaMax - lumaMin;

    bool tooDark = (lumaMax < LUMA_MIN_AA);
    bool notAnEdge = (lumaRange < LUMA_EDGE_MIN);
    if (tooDark || notAnEdge) {
        fragment_rgba = vec4(colorCenter, 1.0);
#if VISUALIZE_BLUR_ONLY
        fragment_rgba = vec4(0.0, 0, 0, 1.0);
#endif
        return;
    }

    float horizontalScore = calcHorizontal(lumas);
    float verticalScore = calcVertical(lumas);
    bool horizontal = (horizontalScore >= verticalScore);

    // Luma values "up" and "down" in the direction orthogonal to the edge
    float orthoDown = (horizontal) ? lumas[DOWN] : lumas[LEFT];
    float orthoUp = (horizontal) ? lumas[UP] : lumas[RIGHT];

    float gradientDown = abs(orthoDown - lumas[CENTER]);
    float gradientUp = abs(orthoUp - lumas[CENTER]);

    vec2 offset = (horizontal) ? vec2(pixelStep.x, 0) : vec2(0, pixelStep.y);
    vec2 uvStep = offset;

    float lumaAverage = lumas[CENTER] * 0.5;
    if (gradientDown >= gradientUp) {
        uvStep = -uvStep;
        lumaAverage += 0.5 * orthoDown;
    } else {
        lumaAverage += 0.5 * orthoUp;
    }

    // Step half a pixel orthogonal to the edge
    if (horizontal) {
        uv.y += uvStep.y * 0.5;
    } else {
        uv.x += uvStep.x * 0.5;
    }


#if VISUALIZE_EDGE_DIR
    if (horizontal) {
        fragment_rgba = vec4(1, 0, 0, 1);
    } else {
        fragment_rgba = vec4(0, 1, 0, 1);
    }
    return;
#endif

    // Blur perpendicular to the edge
    ivec2 extents = ivec2(!horizontal, horizontal);
    vec3 color = vec3(0);
    for (int x = -extents.x; x <= extents.x; x++) {
        for (int y = -extents.y; y <= extents.y; y++) {
            vec2 d = uv + vec2(x, y) * pixelStep;
            color += getRGB(d);
        }
    }
    color /= SAMPLE_DIM;

    fragment_rgba = vec4(color.rgb, 1.0);
}
)";
