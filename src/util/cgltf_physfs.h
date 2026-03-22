#pragma once
/// @brief Code to glue PhysicsFS to CGLTF

#include <common/util.h>
EXTERN_C_BEGIN

#include <cgltf.h>
#include <physfs.h>

cgltf_result cgltf_physfs_read(const struct cgltf_memory_options* memory_options, const struct cgltf_file_options* file_options, const char* path, cgltf_size* size, void** data);
void cgltf_physfs_release(const struct cgltf_memory_options* memory_options, const struct cgltf_file_options* file_options, void* data, cgltf_size size);

/// @brief File interface for CGLTF to interface with PhysicsFS
static cgltf_file_options cgltf_physfs_impl = {
    cgltf_physfs_read,
    cgltf_physfs_release,
    nullptr,
};

EXTERN_C_END