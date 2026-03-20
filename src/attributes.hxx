#pragma once
#include "data_types.hxx"

// All supported vertex attribute slots
typedef enum {
    ATTRIBUTE_POSITION,
    ATTRIBUTE_TEXCOORD,
    ATTRIBUTE_NORMAL,
    ATTRIBUTE_TANGENT,
    ATTRIBUTE_WEIGHT,
    ATTRIBUTE_JOINT,
    ATTRIBUTE_ENUM_MAX,
}attribute_idx;

static const char* attribute_names[] = {
    "Position",
    "Texture Coordinate",
    "Vertex Normal",
    "Vertex Tangent",
    "Weight",
    "Joint Index",
    "[Invalid]",
};

#define TEXT_DEFINE_PREFIXED(prefix, name, val) "#define " #prefix #name " " #val "\n"

#define GLSL_VERSION_PREFIX "#version 330 core\n"

// Expands to the string literal "#define ATTRIBUTE_name val\n"
#define TEXT_DEFINE_ATTRIBUTE(name, val) TEXT_DEFINE_PREFIXED(ATTRIBUTE_, name, val)

// Prepend this to a shader's source code to specify the GLSL version, and
// define the same enum values as above in the shader
#define TEXT_SHADER_DEFINE_ATTRIBUTES \
    GLSL_VERSION_PREFIX               \
    TEXT_DEFINE_ATTRIBUTE(POSITION, 0)          \
    TEXT_DEFINE_ATTRIBUTE(TEXCOORD, 1)          \
    TEXT_DEFINE_ATTRIBUTE(NORMAL, 2)            \
    TEXT_DEFINE_ATTRIBUTE(TANGENT, 3)            \
    TEXT_DEFINE_ATTRIBUTE(WEIGHT, 4)            \
    TEXT_DEFINE_ATTRIBUTE(JOINT, 5)            \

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