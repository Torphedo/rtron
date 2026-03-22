#include "cgltf_physfs.h"
#include <stdlib.h>

cgltf_result cgltf_physfs_read(const struct cgltf_memory_options* memory_options, const struct cgltf_file_options* file_options, const char* path, cgltf_size* size, void** data) {
    PHYSFS_File *f = PHYSFS_openRead(path);
    if (!f) {
        return cgltf_result_file_not_found;
    }

    const PHYSFS_sint64 file_size = PHYSFS_fileLength(f);
    if (file_size == 0) {
        *size = 0;
        PHYSFS_close(f);
        return cgltf_result_data_too_short;
    }

    void *buf = NULL;
    if (memory_options->alloc_func) {
        buf = memory_options->alloc_func(memory_options->user_data, file_size);
    } else {
        buf = malloc(file_size);
    }

    if (!buf) {
        PHYSFS_close(f);
        return cgltf_result_out_of_memory;
    }

    const PHYSFS_sint64 read_bytes = PHYSFS_readBytes(f, buf, file_size);
    PHYSFS_close(f);

    if (read_bytes != file_size) {
        if (memory_options->free_func) {
            memory_options->free_func(memory_options->user_data, buf);
        } else {
            free(buf);
        }
        return cgltf_result_io_error;
    }

    *data = buf;
    *size = file_size;
    return cgltf_result_success;
}

void cgltf_physfs_release(const struct cgltf_memory_options* memory_options, const struct cgltf_file_options* file_options, void* data, cgltf_size size) {
    if (memory_options->free_func) {
        memory_options->free_func(memory_options->user_data, data);
    } else {
        free(data);
    }
}
