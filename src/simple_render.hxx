#pragma once
#include "assets.hxx"

struct framebuffer_t {
    u8* data;
    u16 width;
    u16 height;

    void set_pixel(glm::ivec2 pos, glm::ivec4 color) noexcept;
};

void render(framebuffer_t fb, parsed_obj obj);