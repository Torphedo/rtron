#pragma once
#include <common/int.h>

namespace rtron {
    struct TextureUploadInfo {
        u32 height, width;
        u8 bitsPerPixel;
        u32 glFormat;
        u32 glInternalFormat;
        u32 glSize;
        u32 id;
        bool linearFilter;
        bool compressed;
        bool hasMips;
        u8* data;
        void* bufRoot;

        gl_obj upload() const;
    };
}

/// @brief Upload a texture from a file via PhysicsFS
///
/// The format can be PNG, JPEG, DDS, or KTX2
/// @param path Path in PhysicsFS
/// @param mime_hint A MIME type to use instead of guessing from the file
/// extension (like "image/png")
/// @param linearFilter Whether to use a linear or nearest neighbor filter
/// @return OpenGL texture ID
rtron::TextureUploadInfo load_texture_physfs(const char* path, const char* mime_hint, bool linearFilter);

/// @brief Upload a texture from a buffer
///
/// The format can be PNG, JPEG, DDS, or KTX2
/// @param data The buffer holding the texture data
/// @param mime_hint A MIME type to interpret the data as (like "image/png")
/// @param linearFilter Whether to use a linear or nearest neighbor filter
/// @return OpenGL texture ID
rtron::TextureUploadInfo load_texture_memory(const void* data, u32 size, const char* mime_hint, bool linearFilter);
