#pragma once
#include <common/util.h>
EXTERN_C_BEGIN

#include <common/int.h>

int gl_channelsToMask(u8 channels);

int gl_sizedFormat(u8 unit_size, int mask);
EXTERN_C_END