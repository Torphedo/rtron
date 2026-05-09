#include "assets.hxx"
#include <cstring>
#include <cstdio>
#include <cstdlib>

#include <cgltf.h>
#include <stb_image.h>
#include <common/vmem.h>

#include "data_types.hxx"
#include "rtron_opengl.hxx"
#include "util/cgltf_physfs.h"
#include "util/util.hxx"

void obj_get_info(const char* txt, s32& out_vert_count, s32& out_idx_count, bool& out_has_uvs) {
    assert(txt != nullptr);
    u16 vert_count = 0;
    u16 idx_count = 0;
    bool has_uvs = false;

    const char* line = txt;
    while (*line != 0x00) {
        // Find end of line (NUL or newline)
        const char* line_end = strchr(line, '\n');
        if (!line_end) {
            break;
        }

        if (line[0] != '#') {
            // Faces
            if (strncmp(line, "f ", 2) == 0) {
                // Each face requires 3 indices
                idx_count += 3;
            }
            // Vertex position
            if (strncmp(line, "v ", 2) == 0) {
                vert_count++;
            }
            // vt == vertex texture coordinate
            if (strncmp(line, "vt ", 3) == 0) {
                has_uvs = true;
            }
        }

        // Advance to next line
        line = line_end + 1;
    }

    out_has_uvs = has_uvs;
    out_vert_count = vert_count;
    out_idx_count = idx_count;
}

parsed_obj obj_load(const char* text) {
    parsed_obj out;
    obj_get_info(text, out.vert_count, out.idx_count, out.has_uvs);

    u16* indices = (u16*)calloc(1, out.idx_count * sizeof(*indices));
    glm::vec3* positions = (glm::vec3*)calloc(1, out.vert_count * sizeof(*positions));
    glm::vec2* texcoords = (glm::vec2*)calloc(1, out.vert_count * sizeof(*texcoords));
    glm::vec3* normals = (glm::vec3*)calloc(1, out.vert_count * sizeof(*texcoords));
    if (!positions || !indices) {
        free(indices);
        free(positions);
        free(texcoords);
        return out;
    }

    u32 idx_i = 0; // Pos in index buffer
    u32 pos_i = 0; // Pos in positions array
    u32 uv_i = 0;  // Pos in UV array
    u32 normal_i = 0;  // Pos in normal array
    const char* line = text;
    while (*line != 0x00) {
        // Find end of line (NUL or newline)
        const char* line_end = strchr(line, '\n');
        if (!line_end) {
            break;
        }

        if (line[0] != '#') {
            // Faces
            if (strncmp(line, "f ", 2) == 0) {

                u16 slash_count = 0;
                for (const char* temp = line; temp < line_end; temp++) {
                    slash_count += (*temp == '/');
                }

                u16 idx_temp[3] = {};
                if (slash_count > 0 && slash_count <= 3) {
                    u16 temp[3] = {};
                    sscanf(line, "f %hd/%hd %hd/%hd %hd/%hd",
                           &idx_temp[0], &temp[0], &idx_temp[1], &temp[1], &idx_temp[2], &temp[2]);
                }

                sscanf(line, "f %hd %hd %hd", &idx_temp[0], &idx_temp[1], &idx_temp[2]);

                for (u16 idx : idx_temp) {
                    // OBJ indices start @ 1
                    indices[idx_i++] = idx - 1;
                }
            }

            // Vertex position
            if (strncmp(line, "v ", 2) == 0) {
                glm::vec3 pos = {};
                sscanf(line, "v %f %f %f", &pos.x, &pos.y, &pos.z);
                positions[pos_i++] = pos;
            }

            // vt == vertex texture coordinate
            if (strncmp(line, "vt ", 3) == 0) {
                glm::vec2 uv = {};
                sscanf(line, "vt %f %f", &uv.x, &uv.y);
                texcoords[uv_i++] = uv;
            }

            // vn == vertex texture coordinate
            if (strncmp(line, "vn ", 3) == 0) {
                glm::vec3 normal = {};
                sscanf(line, "vn %f %f %f", &normal.x, &normal.y, &normal.z);
                normals[normal_i++] = normal;
            }
        }

        // Advance to next line
        line = line_end + 1;
    }

    out.indices = indices;
    out.positions = positions;
    out.texcoords = texcoords;
    out.normals = normals;

    if (normal_i == 0) {
        free(out.normals);
        out.normals = nullptr;
    }

    return out;
}

/// Load a texture supported by stb_image.h
/// @param data The image buffer
/// @param size The size of the image data
/// @return The OpenGL texture ID, or 0 on failure
gl_obj load_texture_stbi(const void* data, u32 size) {
    gl_obj out = 0;
    glGenTextures(1, &out);
    if (out == 0) {
        return 0;
    }

    if (false) {
        fail:
        glDeleteTextures(1, &out);
        return 0;
    }

    int x, y, channels;
    void* decoded = stbi_load_from_memory((const stbi_uc*)data, size, &x, &y, &channels, 0);
    if (!decoded) {
        goto fail;
    }

    u32 gl_format = GL_RED;
    switch (channels) {
        case 2:
            gl_format = GL_RG;
            break;
        case 3:
            gl_format = GL_RGB;
            break;
        case 4:
            gl_format = GL_RGBA;
            break;
        default:
            break;
    }

    // Upload to GPU & free CPU buffer
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, out);
    glTexImage2D(GL_TEXTURE_2D, 0, gl_format, x, y, 0, gl_format, GL_UNSIGNED_BYTE, decoded);
    glGenerateMipmap(GL_TEXTURE_2D);
    free(decoded);
    return out;
}

gl_obj load_texture_memory(const void* data, u32 size, const char* mime_hint) {
    const bool hint_png = (strcmp(mime_hint, "image/png") == 0);
    const bool hint_jpeg = (strcmp(mime_hint, "image/jpeg") == 0);
    gl_obj out = 0;

    out = load_texture_stbi(data, size);
    if (out != 0) {
        return out;
    }

    // TODO: The Bobtail DDS parser should take a buffer to work with PhysicsFS
    // TODO: Add DDS support

    return 0;
}

gl_obj load_texture_file(const char* path) {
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
    gl_obj texture = load_texture_memory(buf, size);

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

gl_obj load_cgltf_texture(const cgltf_texture& tex) {
    const auto* image = tex.image;
    const char* mime_type = tex.image->mime_type;
    const auto* buffer = image->buffer_view->buffer;
    const stbi_uc* data = (u8*)buffer->data + image->buffer_view->offset;

    gl_obj out = load_texture_memory(data, image->buffer_view->size, mime_type);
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
            gl_obj tex = load_cgltf_texture(*base_color.texture);
            vb.color_texture = ctx.add_texture(tex);
        }

        if (normal.texture) {
            gl_obj normal_tex = load_cgltf_texture(*normal.texture);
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