#include <glad/glad.h>
#include "rtron_opengl.hxx"

#include "util/scope_timer.hxx"

static const u16 gl_type_table[DATA_TYPE_COUNT] = {
    GL_BYTE, GL_UNSIGNED_BYTE,
    GL_SHORT, GL_UNSIGNED_SHORT,
    GL_INT, GL_UNSIGNED_INT,
    GL_FLOAT, GL_DOUBLE,
};

void rtron::apply_attributes(gl_obj vao, gl_obj vbo, u32 vertex_size, vertex_attribute attributes[ATTRIBUTE_ENUM_MAX]) {
    glVertexArrayVertexBuffer(vao, 0, vbo, 0, vertex_size);
    for (u32 i = 0; i < ATTRIBUTE_ENUM_MAX; i++) {
        const vertex_attribute attr = attributes[i];
        if (!attr.exists) {
            continue;
        }

        const u16 gl_type = gl_type_table[attr.type];

        // Update vertex format w/ OpenGL
        glEnableVertexArrayAttrib(vao, i);
        glVertexArrayAttribFormat(vao, i, attr.components, gl_type, attr.normalized, attr.offset);
        glVertexArrayAttribBinding(vao, i, 0);
    }
}

gl_obj rtron::upload_index_buffer(const void* indices, u32 num_indices) {
    gl_obj obj = 0;
    glCreateBuffers(1, &obj);
    if (obj == 0) {
        return 0; // Failed to create for some reason
    }

    glNamedBufferStorage(obj, num_indices * sizeof(u16), indices, GL_DYNAMIC_STORAGE_BIT);
    return obj;
}

bool rtron::primitive::setup(u32 vertbuf_size, const u16* indices, u32 num_indices) noexcept {
    if (initialized) {
        return true; // Don't setup twice and leak OpenGL objects
    }
    this->vertbuf_size = vertbuf_size;

    glCreateVertexArrays(1, &vao);
    if (vao == 0) {
        return false;
    }

    glCreateBuffers(1, &vbo);
    if (vbo == 0) {
        return false;
    }

    const GLbitfield mappingFlags = GL_MAP_COHERENT_BIT | GL_MAP_WRITE_BIT | GL_MAP_READ_BIT | GL_MAP_PERSISTENT_BIT;
    glNamedBufferStorage(vbo, vertbuf_size, nullptr, GL_DYNAMIC_STORAGE_BIT | mappingFlags);
    rtron::apply_attributes(vao, vbo, vertex_size, attributes);
    idxbuf = upload_index_buffer(indices, num_indices);
    this->num_indices = num_indices;

    initialized = true;
    return true;
}

void rtron::primitive::destroy() noexcept {
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &idxbuf);
}

void* rtron::primitive::mapVertbuf() const noexcept {
    const GLbitfield mappingFlags = GL_MAP_COHERENT_BIT | GL_MAP_WRITE_BIT | GL_MAP_READ_BIT | GL_MAP_PERSISTENT_BIT;
    return glMapNamedBufferRange(vbo, 0, vertbuf_size, mappingFlags);
}

void rtron::primitive::unmapVertbuf() const noexcept {
    glUnmapNamedBuffer(vbo);
}

void rtron::mesh::render(render_context& ctx, const rtron::mesh_instance& instance, glm::mat4 portal_xform) const noexcept {
    if (!this->active) {
        return;
    }

    glBindTextureUnit(2, ctx.shadowmap_depth.depth_tex);
    glUniformMatrix4fv(ctx.uniform_skin_xforms, instance.skin_pose.size(), GL_FALSE, (float*)instance.skin_pose.data());

    for (const primitive& prim : primitives) {
        if (!prim.active) {
            continue;
        }

        glBindVertexArray(prim.vao);

        const glm::mat4 xform = instance.transform(prim.joint_idx);
        glm::mat4 modelT = portal_xform * xform;

        glUniformMatrix4fv(ctx.uniform_model, 1, GL_FALSE, (float*)&modelT);

        glBindTextureUnit(0, ctx.textures[prim.color_texture]);
        glBindTextureUnit(1, ctx.textures[prim.normal_texture]);

        // Draw normally
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, prim.idxbuf);
        glDrawElements(index_mode, prim.num_indices, GL_UNSIGNED_SHORT, 0);

        if (prim.outline) {
            ScopedShader s(ctx, ctx.outline_shader);
            // The better outline method is to move vertices out by their normal.
            // If there's no normals, we scale it instead.
            const bool has_normal = prim.attributes[ATTRIBUTE_NORMAL].exists;
            if (!has_normal) {
                modelT = glm::scale(xform, glm::vec3(1.1f, 1.1f, 1.1f));
            }
            glUniformMatrix4fv(ctx.uniform_model, 1, GL_FALSE, (float*)&modelT);

            // Render the mesh inside out to create an outline.
            glCullFace(GL_FRONT);
            glDrawElements(index_mode, prim.num_indices, GL_UNSIGNED_SHORT, 0);
            glCullFace(GL_BACK);
        }
    }

    glBindTextureUnit(0, 0);
    glBindTextureUnit(1, 0);
    glBindTextureUnit(2, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void rtron::mesh::destroy() noexcept {
    for (primitive& p : primitives) {
        p.destroy();
    }
}

/* === Mesh instance implementation === */

glm::mat4 rtron::mesh_instance::transform(u32 joint_idx) const noexcept {
    if (joint_idx < anim_pose.size()) {
        return anim_pose[joint_idx];
    }

    return glm::identity<glm::mat4>();
}

void rtron::mesh_instance::update_animation(u32 anim_id, float delta_time) noexcept {
    scope_timer timer("instanceUpdateAnimation");
    const rtron::armature skel = mesh.skeleton;
    const u32 joint_count = skel.inv_bind_pose.size();

    anim_pose.resize(joint_count);
    for (s32 i = 0; i < joint_count; i++) {
        const s32 parent = skel.parents[i];
        const glm::mat4& bindChild = skel.bind_pose[i];
        auto invBindParent = glm::identity<glm::mat4>();
        if (parent >= 0) {
            invBindParent = skel.inv_bind_pose[parent];
        }
        glm::mat4 diff = invBindParent * bindChild;

        if (i == 3) {
            const float angle = glm::radians(45.0f);
            // glm::mat4 rot = glm::rotate(glm::identity<glm::mat4>(), angle, glm::vec3(1, 0, 0));
            auto temp = glm::translate(glm::identity<glm::mat4>(), glm::vec3(0, 0, 0.5f));
            diff = diff * temp;
        }

        glm::mat4 anim = bindChild;
        if (parent >= 0) {
            anim = anim_pose[parent] * diff;
        }

        anim_pose[i] = anim;
    }
}

void rtron::mesh_instance::update_skinning(u32 anim_id, float delta_time) noexcept {
    scope_timer timer("instanceUpdateSkinning");
    const rtron::armature skel = mesh.skeleton;
    skin_pose.clear();

    // The skinning matrix transforms a vertex from the bind pose to the
    // animated pose. The animation pose transform goes from the origin to the
    // bone's animated position.
    // In a skinned mesh, the vertices are already in the bind pose (T-pose).
    // So, we use the inverse bind pose to make the vertices relative to the
    // bone (put them in skin space) before applying the animation pose.
    for (u32 i{}; i < skel.inv_bind_pose.size(); i++) {
        const glm::mat4& inv_bind = skel.inv_bind_pose[i];
        const glm::mat4& bind = skel.bind_pose[i];
        const glm::mat4& anim = anim_pose[i];

        // - Move vertices relative to bone
        // - Apply animation in bone's local space
        // - Move back to local (model) space
        const glm::mat4 skin = anim * inv_bind;
        skin_pose.push_back(skin);
    }
}

void rtron::mesh_instance::render(render_context& ctx, glm::mat4 portal_xform) const noexcept {
    mesh.render(ctx, *this, portal_xform);
}

rtron::mesh_instance::mesh_instance(const rtron::mesh& mesh, glm::mat4 xform)
    : mesh(mesh), xform(xform)
{
    return;
}
