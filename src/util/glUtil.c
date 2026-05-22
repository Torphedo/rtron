#include "glUtil.h"
#include <glad/glad.h>
#include <common/logging.h>

int gl_channelsToMask(u8 channels) {
    switch (channels) {
    case 1: return GL_RED;
    case 2: return GL_RG;
    case 3: return GL_RGB;
    case 4: return GL_RGBA;
    default:
        LOG_MSG(error, "Unsupported channel count (%d)\n", channels);
        return 0;
    }
}

int gl_sizedFormat(u8 unit_size, int mask) {
    switch (unit_size) {
    case 1:
        switch (mask) {
        case GL_RED: return GL_R8;
        case GL_RG: return GL_RG8;
        case GL_RGB: return GL_RGB8;
        case GL_RGBA: return GL_RGBA8;
        }
        break;
    case 2:
        switch (mask) {
            case GL_RED: return GL_R16;
            case GL_RG: return GL_RG16;
            case GL_RGB: return GL_RGB16;
            case GL_RGBA: return GL_RGBA16;
        }
        break;
    }

    LOG_MSG(error, "Unsupported texture format (unit size = %d bytes, GL format mask = %d)!\n", unit_size, mask);
    return 0;
}

void gl_setTextureSettings(gl_obj tex, bool linearFilter, int wrapMode) {
    int minFilter = linearFilter ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_NEAREST;
    int magFilter = linearFilter ? GL_LINEAR : GL_NEAREST;
    // Wrapping & filtering settings
    glTextureParameteri(tex, GL_TEXTURE_WRAP_S, wrapMode);
    glTextureParameteri(tex, GL_TEXTURE_WRAP_T, wrapMode);
    glTextureParameteri(tex, GL_TEXTURE_MIN_FILTER, minFilter);
    glTextureParameteri(tex, GL_TEXTURE_MAG_FILTER, magFilter);
    glTextureParameterf(tex, GL_TEXTURE_MAX_ANISOTROPY, 16.0f);

}

bool gl_hasBC7() {
    GLint supported = 0;
    glGetInternalformativ(GL_TEXTURE_2D, GL_COMPRESSED_RGBA_BPTC_UNORM_ARB, GL_INTERNALFORMAT_SUPPORTED, 1, &supported);

    return supported == GL_TRUE;
}