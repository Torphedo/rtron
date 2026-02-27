#pragma once
#include "data_types.hxx"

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
    u16 offset;
    data_type type;
    u8 components; // This can only be between 1 and 4
    // If true, OpenGL will divide integer values by the maximum value for their
    // type (i.e, INT32_MAX or INT16_MAX).
    bool normalized;

    // Whether this entry is used (the poor man's std::optional).
    bool exists;
}vertex_attribute;
