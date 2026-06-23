#include "assets.hxx"
#include <cstring>
#include <thread>
#include <vector>

#include <cgltf.h>
#include <mutex>

#include "data_types.hxx"
#include "rtron_opengl.hxx"
#include "util/cgltf_physfs.h"
#include "util/util.hxx"
#include "util/scope_timer.hxx"
#include "util/math.hxx"
#include "textures.hxx"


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

/// Upload a GLTF texture to the GPU
rtron::TextureUploadInfo load_cgltf_texture(const cgltf_texture& tex, bool linearFilter) {
    rtron::TextureUploadInfo out = {};
    const auto* image = tex.image;
    if (!image && tex.has_basisu) {
        image = tex.basisu_image;
    }
    if (!image) {
        return out;
    }
    const char* mime_type = image->mime_type;

    if (!image->buffer_view) {
        out = load_texture_physfs(image->uri, "", linearFilter);
        return out;
    }

    const auto* buffer = image->buffer_view->buffer;
    const void* data = (u8*)buffer->data + image->buffer_view->offset;

    if (data) {
        out = load_texture_memory(data, image->buffer_view->size, mime_type, linearFilter);
    } else {
        LOG_MSG(warning, "Data is missing??\n");
    }

    if (out.data) {
        return out;
    }

    LOG_MSG(error, "Unsupported texture format '%s'\n", mime_type);
    assert(false && "Programmer error: unsupported texture format");
    return {};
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

/// Get the texture ID of a texture view, loading it if needed
u32 cgltf_texture_view_index(const cgltf_data* data, const cgltf_texture_view* texView) {
    const cgltf_texture* tex = texView->texture;
    const cgltf_image* image = tex->image;
    if (!image && tex->has_basisu) {
        image = tex->basisu_image;
    }

    const u32 idx = cgltf_image_index(data, image) + 1;
    return idx;
}

bool load_primitive_cgltf(const cgltf_data* data, const cgltf_primitive& prim, rtron::mesh& out_mesh, render_context& ctx) {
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
    vb.aabb = aabbFromVertices(buffer, vertex_size, buffer_size);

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
            vb.color_texture = cgltf_texture_view_index(data, &base_color);
        }

        if (normal.texture) {
            vb.normal_texture = cgltf_texture_view_index(data, &normal);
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

// Helper function that outputs the texture description through a pointer
void parseTexture(const cgltf_data* data, std::mutex* lock, std::unordered_map<u32, bool>* seenIDs, const cgltf_texture_view* texView, bool linearFilter, rtron::TextureUploadInfo* infoOut) {
    const cgltf_texture* tex = texView->texture;
    const u32 idx = cgltf_texture_view_index(data, texView);

    auto& idMap = *seenIDs;

    // Make sure we only load textures once
    lock->lock();
    if (idMap.count(idx) != 0) {
        lock->unlock();
        return;
    }

    // Claim the texture for this thread
    idMap[idx] = true;
    lock->unlock();

    *infoOut = load_cgltf_texture(*tex, linearFilter);
    infoOut->id = idx;
}

/// Find all referenced texture data/files, and load/decode them
///
/// This function uses all available threads.
/// @param data The GLTF file
/// @return Texture descriptions ready to upload to OpenGL
std::vector<rtron::TextureUploadInfo> parse_all_textures_cgltf(cgltf_data* data) {
    scope_timer timer("load_textures");

    // We use a dead simple (suboptimal) thread pool to run texture parsing
    // tasks, and have the outputs go into the array below
    const u32 maxThreads = std::thread::hardware_concurrency();
    std::vector<std::optional<std::thread>> threads(maxThreads);
    std::vector<rtron::TextureUploadInfo> textures(data->materials_count * 2);
    std::unordered_map<u32, bool> seenIDs;
    std::mutex seenIDsLock;
    memset(textures.data(), 0, textures.size() * sizeof(textures[0]));

    u32 texPos = 0;
    u32 threadID = 0;
    for (u32 i = 0; i < data->materials_count; i++) {
        const cgltf_material& mat = data->materials[i];
        if (!mat.has_pbr_metallic_roughness) {
            continue;
        }

        const cgltf_texture_view* colorTex = &mat.pbr_metallic_roughness.base_color_texture;
        if (colorTex->texture) {
            auto* tex = &textures[texPos++];
            if (threads[threadID]) {
                threads[threadID]->join();
            }
            threads[threadID++] = std::thread(parseTexture, data, &seenIDsLock, &seenIDs, colorTex, false, tex);
        }
        threadID %= threads.size();

        if (mat.normal_texture.texture) {
            auto* tex = &textures[texPos++];
            if (threads[threadID]) {
                threads[threadID]->join();
            }
            threads[threadID++] = std::thread(parseTexture, data, &seenIDsLock, &seenIDs, &mat.normal_texture, true, tex);
        }
        threadID %= threads.size();
    }

    for (auto& t : threads) {
        if (t) {
            t->join();
        }
    }

    return textures;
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

    std::vector<rtron::TextureUploadInfo> textures = parse_all_textures_cgltf(data);
    for (u32 i = 0; i < textures.size(); i++) {
        rtron::TextureUploadInfo& tex = textures[i];
        if (tex.data) {
            ctx.add_texture(tex.id, tex.upload());
            free(tex.bufRoot);
        }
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
            load_primitive_cgltf(data, prim, new_mesh, ctx);
        }

        // Read inverse bind matrices from the skin
        load_skin_cgltf(data, node, new_mesh.skeleton);

        out_instances.emplace_back(new_mesh);
    }

    cgltf_free(data);
    return true;
}
