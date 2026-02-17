#pragma once
#include "data_types.h"

// All supported vertex attribute slots
typedef enum {
    ATTRIBUTE_POSITION,
    ATTRIBUTE_TEXCOORD,
    ATTRIBUTE_LIGHTMAP_TEXCOORD,
    ATTRIBUTE_NORMAL,
    ATTRIBUTE_BLENDIDX,
    ATTRIBUTE_WEIGHT,
    ATTRIBUTE_ENUM_MAX,
}attribute_idx;

static const char* attribute_names[] = {
    "Position",
    "Texture Coordinates",
    "Lighting Texture Coordinates",
    "Vertex Normal",
    "Bone Index",
    "Weight",
    "[Invalid]",
};

// Vertex attribute data for glVertexAttribPointer()
typedef struct {
    data_type type;
    u16 offset;
    // A value to divide each component by before using it. Unused if 0
    u16 divisor;
    u8 components; // This can only be between 1 and 4

    // Whether this entry is used (the poor man's std::optional).
    bool exists;
}vertex_attribute;
