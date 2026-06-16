#include "textures.hxx"
#include <math.h>
#include <glad/glad.h>
#include <transcoder/basisu_transcoder.h>
#include <stb_image.h>
#include <physfs.h>

#include <common/image.h>
#include <common/logging.h>
#include <common/path.h>
#include "util/glUtil.h"
#include "util/scope_timer.hxx"

int basisuFormatToGL(basist::transcoder_texture_format format) {
    switch (format) {
        case basist::transcoder_texture_format::cTFBC1_RGB: return GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
        case basist::transcoder_texture_format::cTFBC3_RGBA: return GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
        case basist::transcoder_texture_format::cTFBC4_R: return GL_COMPRESSED_RED_RGTC1;
        case basist::transcoder_texture_format::cTFBC5_RG: return GL_COMPRESSED_RG_RGTC2;
        case basist::transcoder_texture_format::cTFBC6H: return GL_COMPRESSED_RGB_BPTC_UNSIGNED_FLOAT_ARB;
        case basist::transcoder_texture_format::cTFBC7_RGBA: return GL_COMPRESSED_RGBA_BPTC_UNORM_ARB;
        default: assert(false); return 0;
    }
}

int basisuBlockSize(basist::transcoder_texture_format format) {
    switch (format) {
        case basist::transcoder_texture_format::cTFBC1_RGB: return 8;
        case basist::transcoder_texture_format::cTFBC3_RGBA: return 16;
        case basist::transcoder_texture_format::cTFBC4_R: return 8;
        case basist::transcoder_texture_format::cTFBC5_RG: return 16;
        case basist::transcoder_texture_format::cTFBC6H: return 16;
        case basist::transcoder_texture_format::cTFBC7_RGBA: return 16;
        default: assert(false); return 0;
    }
}

basist::transcoder_texture_format pickBestFormat(bool hasAlpha) {
    // Khronos recommends we prioritize formats in this order:
    //   ASTC, BC7, BC3, BC1, RGBA8
    // ASTC has universal support on mobile, but only ~8% support on PC.
    // Intel GPUs (even integrated ones) as old as 2012 all support native ASTC,
    // but it's much slower (in transcoding & even hardware decoding) than BCn.

    // BCn has no mobile support, but universal support on PC.
    // On platforms with older BC formats but no BC7, fall back to BC3 or BC1.
    static bool hasBC7 = gl_hasBC7();
    if (hasBC7) {
        return basist::transcoder_texture_format::cTFBC7_RGBA;
    }
    else if (hasAlpha) {
        return basist::transcoder_texture_format::cTFBC3_RGBA;
    } else {
        // BC1 has a smaller memory footprint
        return basist::transcoder_texture_format::cTFBC1_RGB;
    }
}

gl_obj upload_texture(texture img, bool linearFilter) {
    scope_timer timer("load_dds", true);
    gl_obj texture_id = 0;
    glCreateTextures(GL_TEXTURE_2D, 1, &texture_id);
    if (texture_id == 0) {
        LOG_MSG(error, "Failed to create texture object!\n");
        return 0;
    }

    // TODO: Upload all mip levels instead of having OpenGL generate them
    const GLsizei levels = log2(std::max(img.width, img.height)) + 1;

    if (img.compressed) {
        GLenum format = 0;
        GLint size = (img.height * img.width);
        bool block_compressed = true;
        switch (img.fmt) {
            case DXT3:
                format = GL_COMPRESSED_RGBA_S3TC_DXT3_EXT;
                break;
            case DXT5:
                format = GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
                break;
            case DXT1:
                format = GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
                size /= 2;
                break;
            default:
                block_compressed = false;
                break;
        };

        if (block_compressed) {
            // Re-upload the texture
            glTextureStorage2D(texture_id, levels, format, img.width, img.height);
            glCompressedTextureSubImage2D(texture_id, 0, 0, 0, img.width, img.height, format, size, img.data);
        } else {
            GLenum gl_size = 0;
            GLenum internalFormat = 0;
            GLenum glFormat = GL_RGBA;
            // These aren't considered compressed by OpenGL
            switch (img.fmt) {
                case DDS_FORMAT_BGRA_5551:
                    gl_size = GL_UNSIGNED_SHORT_5_5_5_1;
                    internalFormat = GL_RGB5_A1;
                    break;
                case DDS_FORMAT_BGR_565:
                    gl_size = GL_UNSIGNED_SHORT_5_6_5;
                    internalFormat = GL_RGB5;
                    glFormat = GL_RGB;
                    break;
                case DDS_FORMAT_BGRA_4444:
                    gl_size = GL_UNSIGNED_SHORT_4_4_4_4;
                    internalFormat = GL_RGBA4;
                    break;
                default:
                    LOG_MSG(error, "Unknown bobtail compressed format code: %d\n", img.fmt);
                    // Exit! Otherwise the internal format will be 0 and crash.
                    glDeleteTextures(1, &texture_id);
                    return 0;
            }

            glTextureStorage2D(texture_id, levels, internalFormat, img.width, img.height);
            glTextureSubImage2D(texture_id, 0, 0, 0, img.width, img.height, glFormat, gl_size, img.data);
        }
    } else {
        // "Raw" uncompressed image
        GLenum gl_size = GL_UNSIGNED_BYTE;
        GLint gl_format = gl_channelsToMask(img.channels);
        GLint sized_format = gl_sizedFormat(img.unit_size, gl_format);

        switch (img.unit_size) {
            case 1:
                gl_size = GL_UNSIGNED_BYTE;
                break;
            case 2:
                gl_size = GL_UNSIGNED_SHORT;
                break;
            case 4:
                gl_size = GL_UNSIGNED_INT;
                break;
            default:
                LOG_MSG(warning, "Unknown unit size %d, assuming 8-bit.\n", img.unit_size);
                break;
        }

        glTextureStorage2D(texture_id, levels, sized_format, img.width, img.height);
        glTextureSubImage2D(texture_id, 0, 0, 0, img.width, img.height, gl_format, gl_size, img.data);
    }

    gl_setTextureSettings(texture_id, linearFilter, GL_REPEAT);
    glGenerateTextureMipmap(texture_id);

    return texture_id;
}

/// Load a texture supported by stb_image.h
/// @param data The image buffer
/// @param size The size of the image data
/// @return The OpenGL texture ID, or 0 on failure
gl_obj load_texture_stbi(const void* data, u32 size, bool linearFilter) {
    texture tex = {};
    int x, y, channels;
    {
        scope_timer timer("stbiDecode", true);
        tex.data = stbi_load_from_memory((const stbi_uc*)data, size, &x, &y, &channels, 0);
    }
    if (!tex.data) {
        LOG_MSG(error, "Failed to decode texture!\n");
        return 0;
    }

    tex.width = x;
    tex.height = y;
    tex.unit_size = 1;
    tex.channels = channels;

    // Upload to GPU & free CPU buffer
    gl_obj out = upload_texture(tex, linearFilter);
    free(tex.data);
    return out;
}

gl_obj load_texture_ktx2(const void* data, u32 size, bool linearFilter) {
    scope_timer ktx2_timer("transcode_ktx2", true);

    basist::ktx2_transcoder xcoder;
    if (!xcoder.init(data, size)) {
        LOG_MSG(error, "Invalid KTX2 texture, or unsupported texture format\n");
        return 0;
    }

    const u32 height = xcoder.get_height();
    const u32 width = xcoder.get_width();
    const u32 ktxLevels = xcoder.get_levels();

    const auto format = pickBestFormat(xcoder.get_has_alpha());

    const GLsizei levels = log2(std::max(width, height)) + 1;
    const u32 glFormat = basisuFormatToGL(format);
    gl_obj texture_id = 0;
    glCreateTextures(GL_TEXTURE_2D, 1, &texture_id);
    glTextureStorage2D(texture_id, levels, glFormat, width, height);
    if (!texture_id) {
        LOG_MSG(error, "Failed to create OpenGL texture\n");
        return 0;
    }

    if (!xcoder.start_transcoding()) {
        LOG_MSG(error, "Failed to start KTX2 transcoder\n");
        glDeleteTextures(1, &texture_id);
        return 0;
    }

    // Since mipmaps decrease in size, we can just re-use the same transcoding buffer
    void* targetBuf = malloc(width * height * basisuBlockSize(format));
    if (!targetBuf) {
        LOG_MSG(error, "Failed to allocate temporary transcoding buffer\n");
        glDeleteTextures(1, &texture_id);
        return 0;
    }

    for (u32 i = 0; i < ktxLevels; i++) {
        basist::ktx2_image_level_info info;
        xcoder.get_image_level_info(info, i, 0, 0);

        const u32 mipHeight = height >> i;
        const u32 mipWidth = width >> i;
        const u64 targetSize = info.m_total_blocks * basisuBlockSize(format);

        xcoder.transcode_image_level(info.m_level_index, info.m_layer_index, info.m_face_index, targetBuf, info.m_total_blocks, format);
        glCompressedTextureSubImage2D(texture_id, i, 0, 0, mipWidth, mipHeight, glFormat, targetSize, targetBuf);
    }
    free(targetBuf);
    xcoder.clear();

    if (ktxLevels == 1) {
        scope_timer mipmap_timer("mipmap_ktx2", true);
        glGenerateTextureMipmap(texture_id);
    }
    gl_setTextureSettings(texture_id, linearFilter, GL_REPEAT);

    return texture_id;
}

gl_obj load_texture_memory(const void* data, u32 size, const char* mime_hint, bool linearFilter) {
    const bool hint_png = (strcmp(mime_hint, "image/png") == 0);
    const bool hint_jpeg = (strcmp(mime_hint, "image/jpeg") == 0);
    const bool hint_dds = (strcmp(mime_hint, "image/dds") == 0);
    const bool hint_ktx2 = (strcmp(mime_hint, "image/ktx2") == 0);
    gl_obj out = 0;
    if (hint_png || hint_jpeg) {
        out = load_texture_stbi(data, size, linearFilter);
    }
    else if (hint_dds) {
        texture tex = image_load_memory(data, size, linearFilter);
        out = upload_texture(tex, linearFilter);
    }
    else if (hint_ktx2) {
        out = load_texture_ktx2(data, size, linearFilter);
    } else {
        LOG_MSG(warning, "No MIME type found...\n");
        assert(false);
    }

    return out;
}

gl_obj load_texture_physfs(const char* path, const char* mime_hint, bool linearFilter) {
    scope_timer timer("load_textures", true);
    PHYSFS_File* f = PHYSFS_openRead(path);
    if (!f) {
        LOG_MSG(error, "Failed to open '%s' via PhysicsFS\n", path);
        return 0;
    }

    const u32 size = PHYSFS_fileLength(f);
    void* buf = malloc(size);
    if (!buf) {
        LOG_MSG(error, "Failed to allocate %d bytes for '%s'\n", size, path);
        return 0;
    }

    PHYSFS_readBytes(f, buf, size);
    PHYSFS_close(f);

    if (strlen(mime_hint) == 0) {
        if (path_has_extension(path, "png")) {
            mime_hint = "image/png";
        }
        else if (path_has_extension(path, "jpeg") || path_has_extension(path, "jpg")) {
            mime_hint = "image/jpeg";
        }
        else if (path_has_extension(path, "dds")) {
            mime_hint = "image/dds";
        }
        else if (path_has_extension(path, "ktx2")){
            mime_hint = "image/ktx2";
        } else {
            assert(false && "Unsupported image format!");
        }
    }

    gl_obj texture = load_texture_memory(buf, size, mime_hint, linearFilter);
    if (!texture) {
        LOG_MSG(error, "Failed to load '%s'\n", path);
    }

    free(buf);
    return texture;
}
