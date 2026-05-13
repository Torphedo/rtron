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
