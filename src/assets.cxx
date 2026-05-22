#include "assets.hxx"
#include <cstring>
#include <cstdlib>

#include <cgltf.h>
#include <stb_image.h>
#include <transcoder/basisu_transcoder.h>

#include <common/image.h>
#include <common/path.h>

#include "data_types.hxx"
#include "rtron_opengl.hxx"
#include "util/cgltf_physfs.h"
#include "util/util.hxx"
#include "util/scope_timer.hxx"
#include "util/glUtil.h"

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
    const auto format = basist::transcoder_texture_format::cTFBC3_RGBA;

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

gl_obj load_texture_file(const char* path, const char* mime_hint, bool linearFilter) {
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

    free(buf);
    return texture;
}


// Convert CGLTF component enum to ours
static data_type map_component_type(cgltf_component_type t) {
    switch (t) {
        case cgltf_component_type_r_8:   return DATA_TYPE_S8;
        case cgltf_component_type_r_8u:  return DATA_TYPE_U8;
        case cgltf_component_type_r_16:  return DATA_TYPE_S16;
        case cgltf_component_type_r_16u: return DATA_TYPE_U16;
        case cgltf_component_type_r_32u: return DATA_TYPE_U32;
        case cgltf_component_type_r_32f: return DATA_TYPE_FLOAT;
        default: return DATA_TYPE_FLOAT;
    }
}

// Convert CGLTF attribute enum to ours
static attribute_idx map_attribute(cgltf_attribute_type type) {
    switch (type) {
        case cgltf_attribute_type_position: return ATTRIBUTE_POSITION;
        case cgltf_attribute_type_normal:   return ATTRIBUTE_NORMAL;
        case cgltf_attribute_type_tangent:  return ATTRIBUTE_TANGENT;
        case cgltf_attribute_type_texcoord: return ATTRIBUTE_TEXCOORD;
        case cgltf_attribute_type_weights:  return ATTRIBUTE_WEIGHT;
        case cgltf_attribute_type_joints:  return ATTRIBUTE_JOINT;
        default: return ATTRIBUTE_ENUM_MAX;
    }
}

static const char* cgltf_err_messages[cgltf_result_max_enum] = {
    "Success (not an error)",
    "Data too short",
    "Unknown format",
    "Invalid JSON",
    "Invalid GLTF",
    "Invalid options",
    "File not found",
    "I/O error",
    "Out of memory",
    "Legacy GLTF file",
};

void cgltf_print_error(cgltf_result res) {
    if (res >= cgltf_result_max_enum) {
        LOG_MSG(error, "Invalid CGLTF error code %d\n", res);
        return;
    }
    LOG_MSG(error, "CGLTF error: %s\n", cgltf_err_messages[res]);
}

gl_obj load_cgltf_texture(const cgltf_texture& tex, bool linearFilter) {
    const auto* image = tex.image;
    if (!image && tex.has_basisu) {
        image = tex.basisu_image;
    }
    if (!image) {
        return 0;
    }
    const char* mime_type = image->mime_type;

    gl_obj out = 0;
    if (!image->buffer_view) {
        out = load_texture_file(image->uri, "", linearFilter);
        return out;
    }

    const auto* buffer = image->buffer_view->buffer;
    const stbi_uc* data = (u8*)buffer->data + image->buffer_view->offset;

    if (data) {
        out = load_texture_memory(data, image->buffer_view->size, mime_type, linearFilter);
    } else {
        LOG_MSG(warning, "Data is missing??\n");
    }

    if (out != 0) {
        return out;
    }

    LOG_MSG(error, "Unsupported texture format '%s'\n", mime_type);
    assert(false && "Programmer error: unsupported texture format");
    return 0;
}

u16 load_attributes_cgltf(const cgltf_primitive& prim, vertex_attribute* attributes, u32 num_attributes) {
    u16 running_offset = 0;
    for (size_t i = 0; i < prim.attributes_count; ++i) {
        const cgltf_attribute& attr = prim.attributes[i];
        const attribute_idx idx = map_attribute(attr.type);
        const cgltf_accessor* acc = attr.data;

        const bool unsupported = (idx == ATTRIBUTE_ENUM_MAX);
        const bool out_of_bounds = (idx >= num_attributes);
        if (unsupported || out_of_bounds) {
            continue;
        }

        if (attributes[idx].exists) {
            continue; // This is a second instance of an attribute we aleady know about
        }

        vertex_attribute& out = attributes[idx];
        out.exists = true;
        out.offset = running_offset;
        out.components = cgltf_num_components(acc->type);
        out.normalized = acc->normalized;

        // CGLTF wants to convert everything to f32/u32 and doesn't have an
        // easy way to do a direct native format copy.
        // TODO: Do this with memcpy() or something and keep original attribute format
        // out.type = map_component_type(acc->component_type);
        if (acc->component_type == cgltf_component_type_r_32f) {
            out.type = DATA_TYPE_FLOAT;
        } else {
            out.type = DATA_TYPE_U32;
        }

        running_offset += sizeof_type(out.type) * out.components;
    }

    return running_offset;
}

bool load_primitive_cgltf(const cgltf_primitive& prim, rtron::mesh& out_mesh, render_context& ctx) {
    const cgltf_material* mat = prim.material;

    // Compute vertex size by summing all attribute sizes
    u16 vertex_size = 0;
    for (auto i = 0; i < prim.attributes_count; i++) {
        const cgltf_accessor* acc = prim.attributes[i].data;
        vertex_size += acc->stride;
    }

    // Build vertex buffer
    const size_t vertex_count = prim.attributes[0].data->count;
    const u32 buffer_size = u32(vertex_size * vertex_count);

    u8* buffer = (u8*)calloc(1, buffer_size + vertex_size);
    if (!buffer) {
        LOG_MSG(error, "Failed to allocate %d bytes for vertex buffer.\n", buffer_size);
        return false;
    }

    // Fill attribute descriptors
    rtron::primitive vb = {};
    load_attributes_cgltf(prim, vb.attributes, ARRAY_SIZE(vb.attributes));
    vb.vertex_size = vertex_size;

    // Read each component into our buffer 1 at a time for each vertex
    for (size_t vertIdx = 0; vertIdx < vertex_count; vertIdx++) {
        u8* dst = &buffer[vertIdx * vertex_size];

        for (size_t i = 0; i < prim.attributes_count; ++i) {
            const cgltf_attribute& attr = prim.attributes[i];
            const cgltf_accessor* acc = attr.data;
            const u32 comp_count = cgltf_num_components(acc->type);

            const vertex_attribute native_attr = vb.attributes[map_attribute(attr.type)];
            if (!native_attr.exists) {
                continue;
            }

            const u32 offset = native_attr.offset;
            if (native_attr.type != DATA_TYPE_FLOAT) {
                const u32 comp_size = sizeof_type(native_attr.type) * native_attr.components;
                cgltf_accessor_read_uint(acc, vertIdx, (u32*)(dst + offset), comp_size);
            } else {
                cgltf_accessor_read_float(acc, vertIdx, (float*)(dst + offset), comp_count);
            }
        }
    }

    // Copy indices
    const u16* src_idxbuf = nullptr;
    u32 num_indices = 0;
    if (prim.indices) {
        const cgltf_accessor* acc = prim.indices;
        const cgltf_buffer_view* view = acc->buffer_view;
        src_idxbuf = (u16*)((u8*)view->buffer->data + view->offset + acc->offset);

        num_indices = u32(acc->count);
    }

    if (mat->has_pbr_metallic_roughness) {
        const auto& base_pbr = mat->pbr_metallic_roughness;
        const auto& base_color = base_pbr.base_color_texture;
        const auto& normal = mat->normal_texture;

        if (base_color.texture) {
            gl_obj tex = load_cgltf_texture(*base_color.texture, false);
            vb.color_texture = ctx.add_texture(tex);
        }

        if (normal.texture) {
            gl_obj normal_tex = load_cgltf_texture(*normal.texture, true);
            vb.normal_texture = ctx.add_texture(normal_tex);
        }
    }

    // Store in output
    vb.setup(buffer, buffer_size, src_idxbuf, num_indices);
    out_mesh.primitives.push_back(vb);
    return true;
}

void load_skin_cgltf(const cgltf_data* data, const cgltf_node& node, rtron::armature& skel) {
    if (!node.skin) {
        return;
    }
    assert(node.skin != nullptr);
    cgltf_node** joints = node.skin->joints;
    const cgltf_accessor* acc = node.skin->inverse_bind_matrices;
    const cgltf_buffer_view* view = acc->buffer_view;
    assert(acc->type == cgltf_type_mat4 && "Skeleton inverse bind matrix is not a matrix!");

    // Initialize data for all the joints
    skel.bind_pose.resize(node.skin->joints_count);
    skel.inv_bind_pose.resize(node.skin->joints_count);
    skel.parents.resize(node.skin->joints_count);
    aux::fill_with(skel.parents, -1);
    aux::fill_with(skel.inv_bind_pose, glm::identity<glm::mat4>());

    glm::mat4* buf = skel.inv_bind_pose.data();
    for (auto i = 0; i < node.skin->joints_count; i++) {
        // Save parent information
        const cgltf_node* joint = joints[i];
        const u32 joint_idx = cgltf_node_index(data, joint);
        const s32 parent_idx = cgltf_node_index(data, joint->parent);

        if (parent_idx < node.skin->joints_count) {
            skel.parents[joint_idx] = parent_idx;
            // cgltf_node_transform_local(joint, (float*)&buf[joint_idx]);
            // buf[joint_idx] = glm::inverse(buf[joint_idx]);
            if (joint->has_matrix) {
                memcpy((void *)&buf[joint_idx], joint->matrix, sizeof(joint->matrix));
            }

            // Read inverse bind pose transform
            cgltf_accessor_read_float(acc, joint_idx, (float*)(buf + joint_idx), sizeof(*data));
        }
    }

    for (auto i = 0; i < node.skin->joints_count; i++) {
        skel.bind_pose[i] = glm::inverse(skel.inv_bind_pose[i]);
    }

}

bool load_mesh_from_gltf(const char* path, std::list<rtron::mesh>& out, std::vector<rtron::mesh_instance>& out_instances, render_context& ctx) {
    cgltf_options options = {};
    options.file = cgltf_physfs_impl;
    cgltf_data* data = nullptr;

    if (false) {
    fail:
        LOG_MSG(error, "Failed to load GLTF file '%s'\n", path);
        cgltf_free(data);
        return false;
    }

    cgltf_result res = cgltf_parse_file(&options, path, &data);
    if (res != cgltf_result_success) {
        cgltf_print_error(res);
        goto fail;
    }

    // Load vertex/index buffers
    res = cgltf_load_buffers(&options, data, path);
    if (res != cgltf_result_success) {
        cgltf_print_error(res);
        goto fail;
    }

    if (data->meshes_count < 1) {
        goto fail;
    }

    for (size_t i = 0; i < data->nodes_count; i++) {
        const cgltf_node& node = data->nodes[i];
        if (!node.mesh) {
            continue;
        }

        const cgltf_mesh& src_mesh = *node.mesh;

        rtron::mesh& new_mesh = out.emplace_back();
        for (size_t p = 0; p < src_mesh.primitives_count; p++) {
            const cgltf_primitive& prim = src_mesh.primitives[p];
            load_primitive_cgltf(prim, new_mesh, ctx);
        }

        // Read inverse bind matrices from the skin
        load_skin_cgltf(data, node, new_mesh.skeleton);

        out_instances.emplace_back(new_mesh);
    }

    cgltf_free(data);
    return true;
}