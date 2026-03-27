#pragma once
#include <glad/glad.h>
#include <optional>
#include <vector>
#include <glm/vec3.hpp>

#include <common/vfile.h>
#include "render_context.hxx"
#include "attributes.hxx"
#include "rtron_skeleton.hxx"

namespace rtron {
    gl_obj upload_index_buffer(const void* indices, u32 num_indices);
    void apply_attributes(gl_obj vao, gl_obj vbo, u32 vertex_size, vertex_attribute attributes[ATTRIBUTE_ENUM_MAX]);

    // Static vertex buffer wrapper
    struct vertex_buffer {
        vertex_attribute attributes[ATTRIBUTE_ENUM_MAX] = {};
        // The offset of the *entry*, not of the 0x16 chunk.
        u16 vertex_size = 0;
        gl_obj vbo = 0;
        gl_obj vao = 0;
        gl_obj idxbuf = 0;
        u32 num_indices = 0;
        u16 joint_idx = 0;
        gl_obj color_texture = 0;
        gl_obj normal_texture = 0;

        bool active = true; // Whether to render this mesh
        bool wireframe = false;
        bool outline = true;

        bool initialized = false;

        // Constructor
        // Check the [initialized] field to see if it failed
        bool setup(const void* vertices, u32 vertbuf_size, const u16* indices, u32 num_indices) noexcept;
        // Destructor
        void destroy() noexcept;
    };

    struct mesh_instance;

    struct mesh {
        std::vector<vertex_buffer> gl_vertbufs;
        rtron::armature skeleton;
        bool active = true; // Whether to render this mesh
        u32 index_mode = GL_TRIANGLES;

        void render(render_context& ctx, const rtron::mesh_instance& instance, glm::mat4 portal_xform) const noexcept;
        void destroy() noexcept;
    };

    // An instance of a mesh in the world
    struct mesh_instance {
        // Optional
        glm::mat4 xform = glm::identity<glm::mat4>();

        float anim_frame = 0.0f;
        std::vector<glm::mat4> anim_pose; // Computed every frame
        std::vector<glm::mat4> skin_pose; // Computed every frame for skinned meshes
        const rtron::mesh& mesh;

        glm::mat4 transform(u32 joint_idx) const noexcept;
        void update_animation(u32 anim_id, float delta_time) noexcept;
        void update_skinning(u32 anim_id, float delta_time) noexcept;
        void render(render_context &ctx, glm::mat4 portal_xform) const noexcept;

        explicit mesh_instance(const rtron::mesh& mesh, glm::mat4 xform = glm::identity<glm::mat4>());
    };
}
