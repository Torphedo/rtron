#pragma once
#include <common/util.h>
EXTERN_C_BEGIN

#include <stdbool.h>
#include <common/int.h>

int gl_channelsToMask(u8 channels);

int gl_sizedFormat(u8 unit_size, int mask);

/// @brief Set texture filter, wrapping mode, and enable 16x anisotropic filtering
void gl_setTextureSettings(gl_obj tex, bool linearFilter, int wrapMode);

bool gl_hasBC7();
EXTERN_C_END