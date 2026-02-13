#pragma once
#include <common/int.h>
#include <glm/glm.hpp>

typedef struct {
    bool has_uvs;
    s32 vert_count;
    s32 idx_count;

    u16* indices;
    glm::vec3* positions;
    glm::vec2* texcoords;
}parsed_obj;

parsed_obj obj_load(const char* text);
