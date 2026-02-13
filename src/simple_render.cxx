#include "simple_render.hxx"
#include "util.hxx"

void set_pixel(sw_framebuffer& fb, glm::ivec2 pos, glm::ivec4 color) noexcept {
    u8* pixel = fb.data + 4 * (pos.x + (pos.y * fb.width));
    pixel[0] = color.r;
    pixel[1] = color.g;
    pixel[2] = color.b;
    pixel[3] = color.a;
}

void render_triangle(sw_framebuffer& fb, glm::vec3 v0, glm::vec3 v1, glm::vec3 v2) {
    const glm::vec3 dim = glm::vec3(fb.width, fb.height, 1.0f);
    v0 *= dim;
    v1 *= dim;
    v2 *= dim;

    // AABB min/max for this triangle
    glm::vec3 max = glm::max(glm::max(v0, v1), v2);
    glm::vec3 min = glm::min(glm::min(v0, v1), v2);

    for (u32 x = min.x; x < max.x; x++) {
        for (u32 y = min.y; y < max.y; y++) {
            if (!point_in_triangle(v0, v1, v2, glm::ivec2(x, y))) {
                continue;
            }

            const glm::vec4 color = glm::ivec4(0xFF, 0, 0, 0xFF);
            set_pixel(fb, glm::ivec2(x, y), color);
        }
    }
}

void render(sw_framebuffer& fb, parsed_obj obj) {
    for (auto i = 0; i < MAX(0, obj.idx_count - 2); i += 3) {
        u16* indices = &obj.indices[i];

        const glm::vec3& v0 = obj.positions[indices[i+0]];
        const glm::vec3& v1 = obj.positions[indices[i+1]];
        const glm::vec3& v2 = obj.positions[indices[i+2]];

        render_triangle(fb, v0, v1, v2);
    }
}
