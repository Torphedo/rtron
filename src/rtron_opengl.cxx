#include <glad/glad.h>
#include "rtron_opengl.hxx"

#include "scope_timer.hxx"

/* === Static index buffer implementation === */

const u16 gl_type_table[DATA_TYPE_COUNT] = {
    GL_BYTE, GL_UNSIGNED_BYTE,
    GL_SHORT, GL_UNSIGNED_SHORT,
    GL_INT, GL_UNSIGNED_INT,
    GL_FLOAT, GL_DOUBLE,
};

void edit_menu(vertex_attribute& attr) {
#if 0
    const u8 min_components = 1;
    const u8 max_components = 4;
    ImGui::ScopedWidth width(20);

    ImGui::SliderScalar("# Components", ImGuiDataType_U8, &attr.components, &min_components, &max_components);
    ImGui::InputU16("Offset", &attr.offset);

    if (ImGui::BeginCombo("Data Type", nameof_type(attr.type))) {
        for (u32 i = 0; i < ARRAY_SIZE(data_type_names); i++) {
            // https://github.com/ocornut/imgui/issues/1658
            const bool selected = (attr.type == i);
            if (ImGui::Selectable(data_type_names[i])) {
                attr.type = data_type(i); // Update selection
            }
            if (selected) {
                // Focus on the selected entry
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
    ImGui::Checkbox("Enable attribute", &attr.exists);
#endif
}

rtron::index_buffer::index_buffer(const void* indices, u32 num_indices)
    : indices(indices), num_indices(num_indices)
{
    glGenBuffers(1, &obj);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, obj);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, num_indices * sizeof(u16), indices, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void rtron::index_buffer::destroy() noexcept {
    glDeleteBuffers(1, &obj);
}

/* === Static vertex buffer implementation === */

bool rtron::vertex_buffer::setup() noexcept {
    if (initialized) {
        return true; // Don't setup twice and leak OpenGL objects
    }

    glGenVertexArrays(1, &vao);
    if (vao == 0) {
        return false;
    }

    glGenBuffers(1, &vbo);
    if (vbo == 0) {
        return false;
    }

    initialized = true;
    if (!upload_vertex_buf(buffer, buffer_size)) {
        return false;
    }
    if (!apply_attributes()) {
        return false;
    }

    return true;
}

void rtron::vertex_buffer::destroy() noexcept {
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
}

bool rtron::vertex_buffer::upload_vertex_buf(const void* buf, u32 size) noexcept {
    if (!initialized) {
        return false;
    }

    buffer = buf;
    buffer_size = size;
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, size, buf, GL_DYNAMIC_DRAW); 
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    return true;
}

bool rtron::vertex_buffer::apply_attributes() const noexcept {
    if (!initialized) {
        return false;
    }

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    for (u32 i = 0; i < ARRAY_SIZE(attributes); i++) {
        const vertex_attribute attr = attributes[i];
        if (!attr.exists) {
            continue;
        }

        const u16 gl_type = gl_type_table[attr.type];

        // Update vertex format w/ OpenGL
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, attr.components, gl_type, attr.normalized, this->vertex_size, (void*)(u64)attr.offset);
    }
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    
    return true;
}

void rtron::vertex_buffer::edit_menu() noexcept {
#if 0
    const char* format_settings_help = "These may help if a model looks corrupted, or textures are applied wrong.";

    const bool format_settings = ImGui::CollapsingHeader("Vertex Format Settings");
    // Tooltip is placed on header, even if collapsed
    ImGui::SetItemTooltip(format_settings_help);

    if (format_settings) {
        ImGui::ScopedIndent indent(ImGui::CharWidth(2));
        ImGui::ScopedWidth width(20);

        ImGui::InputU16("Vertex size", &this->vertex_size);
        ImGui::InputU32("UV Divisor", &this->uv_divisor);

        // Edit menus per attribute
        if (ImGui::CollapsingHeader("Vertex Attributes")) {
            ImGui::ScopedIndent indent2(ImGui::CharWidth(2));
            if (ImGui::Button("Apply attribute changes")) {
                this->apply_attributes();
            }

            for (u32 i = 0; i < ARRAY_SIZE(attributes); i++) {
                // Give child window a unique name to avoid ImGui errors
                char label[32] = {0};
                snprintf(label, sizeof(label) - 1, "##%d", i);
                ImGui::Text("%s:", attribute_names[i]);
                ImGui::BeginChild(label, ImVec2(0, 0), ImGuiChildFlags_AutoResizeY);

                ::edit_menu(attributes[i]);

                ImGui::NewLine();
                ImGui::EndChild();
            }
        }
    }
#endif
}

void rtron::mesh::render(render_context& ctx, const rtron::mesh_instance& instance) const noexcept {
    if (!this->active) {
        return;
    }

    for (const index_buffer& idxbuf : idxbufs) {
        const vertex_buffer& gl_vertbuf = gl_vertbufs[idxbuf.vertbuf_idx];
        if (!idxbuf.active || !gl_vertbuf.active) {
            continue;
        }

        // TODO: Restore wireframe functionality
        // ctx.fbo.set_wireframe(gl_vertbuf.wireframe || ctx.wireframe);
        glBindVertexArray(gl_vertbuf.vao);
        glm::mat4 xform = instance.transform(idxbuf.joint_idx);
        glm::mat4 cam_xform = ctx.cam.proj_view();

        glm::mat4 pvm = cam_xform * xform;

        glUniformMatrix4fv(ctx.uniform_pvm, 1, GL_FALSE, (float*)&pvm);
        glUniformMatrix4fv(ctx.uniform_skin_xforms, instance.skin_pose.size(), GL_FALSE, (float*)instance.skin_pose.data());

        // TODO: Textures coupled to Phantom Dust
#if 0
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex_manager.get(alr, material.texture_idx));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        u32 normal_idx = material.normal_idx;
        u32 lightmap_idx = 0;
        if (material.vertbuf_format == ALR_VERTFMT_LBTS) {
            lightmap_idx = material.normal_idx;
            normal_idx = material.normal_backup_idx;
        }

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, tex_manager.get(alr, normal_idx));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        glActiveTexture(GL_TEXTURE2);
        if (lightmap_idx == 0) {
            // Make sure lightmap samples all zeroes
            glBindTexture(GL_TEXTURE_2D, 0);
        } else {
            glBindTexture(GL_TEXTURE_2D, tex_manager.get(alr, lightmap_idx));
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        }
#endif

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, idxbuf.obj);

        glDrawElements(index_mode, idxbuf.num_indices, GL_UNSIGNED_SHORT, 0);
        if (idxbuf.draw_outline) {
            ScopedShader s(ctx, ctx.outline_shader);
            const bool has_normal = gl_vertbuf.attributes[ATTRIBUTE_NORMAL].exists;
            if (!has_normal) {
                xform = glm::scale(xform, glm::vec3(1.1f, 1.1f, 1.1f));
                pvm = cam_xform * xform;
            }
            glUniformMatrix4fv(ctx.uniform_pvm, 1, GL_FALSE, (float*)&pvm);

            glCullFace(GL_FRONT);
            glDrawElements(index_mode, idxbuf.num_indices, GL_UNSIGNED_SHORT, 0);
            glCullFace(GL_BACK);
        }
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void rtron::mesh::destroy() noexcept {
    for (index_buffer& idxbuf : idxbufs) {
        idxbuf.destroy();
    }

    for (vertex_buffer& vertbuf : gl_vertbufs) {
        vertbuf.destroy();
    }
}

rtron::mesh rtron::load_mesh(u32 idx) {
    rtron::mesh out = {};
    // TODO: Coupled to Phantom Dust
#if 0
    alr_model_desc model = alr.model_at_idx(idx);
    out.chunks = model;

    if (!model.vert_chunk) {
        LOG_MSG(error, "Failed to load static mesh!\n");
        return out;
    }

    // Get the actual vertex buffer
    const u8* resbuf = alr.resource_buffer();

    for (u32 i = 0; i < model.vert_chunk->num_entries; i++) {
        vertex_buffer vertbuf = {};
        const vertbuf_entry& entry = model.vert_chunk->entries[i];
        const u8* vertices = resbuf + entry.data_ptr;

        // Upload vertex buffer
        vertbuf.setup();
        vertbuf.upload_vertex_buf(vertices, entry.vertex_size * entry.vertex_count);
        get_vert_attribute(&vertbuf, entry);
        vertbuf.apply_attributes();
        out.gl_vertbufs.push_back(vertbuf);
    }

    // We need offsets for the index buffer object
    const ptrdiff_t idx_chunk_offset = (ptrdiff_t)model.idx_chunk - (ptrdiff_t)alr.data;
    vfile vf = vfile_open(alr.data, alr.alr_size);
    vfile_seek(&vf, idx_chunk_offset);

    // Parse all index buffers
    auto* chunk = (chunk_generic*)vfile_cur(vf);
    while (chunk->id != ALR_ID_END_INDICES) {
        const idxbuf_header* idx_header = (idxbuf_header*)vfile_cur(vf);
        if (chunk->id == 0x2) {
            index_buffer idxbuf(vf.pos);
            glGenBuffers(1, &idxbuf.obj);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, idxbuf.obj);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx_header->num_indices * sizeof(u16), idx_header->indices, GL_DYNAMIC_DRAW);

            const vertbuf_entry* entries = model.vert_chunk->entries;
            if (entries[idx_header->vertex_buf].vertex_size == 12) {
                // This only has space for position, it'll be a solid color and look
                // ugly in the viewport.
                out.gl_vertbufs[idx_header->vertex_buf].active = false;
            }

            out.idxbufs.push_back(idxbuf);
        }

        // Prepare to read next index buffer
        vfile_seek(&vf, chunk->size);
        chunk = (chunk_generic*)vfile_cur(vf);
        assert(chunk->id < 0x15);
    }
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    // Calculate bind pose matrices
    const u32 joint_count = model.skel_chunk->joint_count;
    out.bind_pose.reserve(joint_count);
    for (u32 i = 0; i < model.skel_chunk->joint_count; i++) {
        const glm::mat4 xform = alr::joint_bind_xform(model.skel_chunk, i);
        out.bind_pose.push_back(xform);
    }
#endif

    return out;
}

/* === Mesh instance implementation === */

glm::mat4 rtron::mesh_instance::transform(u32 joint_idx) const noexcept {
    if (joint_idx < anim_pose.size()) {
        return anim_pose[joint_idx];
    }

    return glm::identity<glm::mat4>();
}

void rtron::mesh_instance::update_animation(u32 anim_id, float delta_time) noexcept {
    scope_timer timer("instanceUpdateAnimation", true);

    // TODO: Coupled to Phantom Dust
#if 0
    const chunk_armature* skel = mesh.chunks.skel_chunk;
    anim_pose.resize(skel->joint_count);

    anim_frame += delta_time / FRAMETIME_24FPS;
    for (u32 i{}; i < skel->joint_count; i++) {
        anim_pose[i] = alr.joint_final_xform(skel, anim_id, i, anim_frame);
    }
#endif
}

void rtron::mesh_instance::update_skinning(u32 anim_id, float delta_time) noexcept {
    scope_timer timer("instanceUpdateSkinning", true);
    skin_pose.clear();
    for (const auto& m : mesh.bind_pose) {
        skin_pose.emplace_back(m);
    }

    // The skinning matrix transforms a vertex from the bind pose to the
    // animated pose. The animation pose transform goes from the origin to the
    // bone's animated position.
    // In a skinned mesh, the vertices are already in the bind pose (T-pose),
    // not the origin. So, we invert the bind pose to make their coordinates
    // relative to the bone (aka. skin space) before applying the animation pose.
    for (u32 i{}; i < mesh.joint_count; i++) {
        const glm::mat4 inv_bind = glm::inverse(mesh.bind_pose[i]);
        const glm::mat4 skin = anim_pose[i] * inv_bind;
        skin_pose.push_back(skin);
    }
}

void rtron::mesh_instance::render(render_context& ctx) const noexcept {
    mesh.render(ctx, *this);
}

rtron::mesh_instance::mesh_instance(const rtron::mesh& mesh, glm::mat4 xform)
    : mesh(mesh), xform(xform)
{
    return;
}