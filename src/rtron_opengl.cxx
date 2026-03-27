#include <glad/glad.h>
#include "rtron_opengl.hxx"

#include "util/scope_timer.hxx"

/* === Static index buffer implementation === */

gl_obj rtron::upload_index_buffer(const void* indices, u32 num_indices) {
    gl_obj obj = 0;
    glGenBuffers(1, &obj);
    if (obj == 0) {
        return 0; // Failed to create for some reason
    }

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, obj);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, num_indices * sizeof(u16), indices, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    return obj;
}

rtron::index_buffer::index_buffer(const void* indices, u32 num_indices)
    : num_indices(num_indices)
{
    obj = upload_index_buffer(indices, num_indices);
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
    glBufferData(GL_ARRAY_BUFFER, size, buf, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    return true;
}

static const u16 gl_type_table[DATA_TYPE_COUNT] = {
    GL_BYTE, GL_UNSIGNED_BYTE,
    GL_SHORT, GL_UNSIGNED_SHORT,
    GL_INT, GL_UNSIGNED_INT,
    GL_FLOAT, GL_DOUBLE,
};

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

void rtron::mesh::render(render_context& ctx, const rtron::mesh_instance& instance, glm::mat4 portal_xform) const noexcept {
    if (!this->active) {
        return;
    }

    for (const index_buffer& idxbuf : idxbufs) {
        const vertex_buffer& gl_vertbuf = gl_vertbufs[idxbuf.vertbuf_idx];
        if (!gl_vertbuf.active) {
            continue;
        }

        glBindVertexArray(gl_vertbuf.vao);

        const glm::vec3 facing = ctx.cam.facing();
        glm::mat4 xform = instance.transform(idxbuf.joint_idx);
        glm::mat4 cam_xform = ctx.cam.proj_view();

        glm::mat4 pvm = cam_xform * portal_xform * xform;

        glUniform3f(ctx.uniform_cam_dir, facing.x, facing.y, facing.z);
        glUniformMatrix4fv(ctx.uniform_pvm, 1, GL_FALSE, (float*)&pvm);
        glUniformMatrix4fv(ctx.uniform_skin_xforms, instance.skin_pose.size(), GL_FALSE, (float*)instance.skin_pose.data());

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, ctx.textures[gl_vertbuf.color_texture]);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, ctx.textures[gl_vertbuf.normal_texture]);

        // Draw normally
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, idxbuf.obj);
        glDrawElements(index_mode, idxbuf.num_indices, GL_UNSIGNED_SHORT, 0);

        if (gl_vertbuf.outline) {
            ScopedShader s(ctx, ctx.outline_shader);
            // The better outline method is to move vertices out by their normal.
            // If there's no normals, we scale it instead.
            const bool has_normal = gl_vertbuf.attributes[ATTRIBUTE_NORMAL].exists;
            if (!has_normal) {
                xform = glm::scale(xform, glm::vec3(1.1f, 1.1f, 1.1f));
                pvm = cam_xform * xform;
            }
            glUniformMatrix4fv(ctx.uniform_pvm, 1, GL_FALSE, (float*)&pvm);

            // Render the mesh inside out to create an outline.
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