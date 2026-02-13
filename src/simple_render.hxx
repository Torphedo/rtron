#pragma once
#include "assets.hxx"
#include "sw_framebuffer.hxx"

/// Set a single pixel in the framebuffer
/// @param fb Framebuffer output
/// @param pos Pixel coordinates to write to
/// @param color RGBA color data
void set_pixel(sw_framebuffer& fb, glm::ivec2 pos, glm::ivec4 color) noexcept;

/// @brief Render a static model
/// @param fb Framebuffer output
/// @param obj The model to render
void render(sw_framebuffer& fb, parsed_obj obj);