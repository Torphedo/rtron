#pragma once
#include <glad/glad.h>
#include <optional>
#include <vector>
#include <glm/vec3.hpp>

#include <common/vfile.h>
#include "render_context.hxx"
#include "attributes.hxx"

namespace rtron {
    // Static index buffer wrapper
    struct index_buffer {
        // OpenGL object to bind to GL_ELEMENT_ARRAY_BUFFER
        gl_obj obj = 0;
        bool active = true; // Whether to render this index buffer
        bool draw_outline = true;
        u32 vertbuf_idx = 0;
        const void* indices = nullptr;
        u32 num_indices = 0;
        u16 joint_idx = 0;

        index_buffer() = default;
        index_buffer(const void* indices, u32 buf_size);
        void destroy() noexcept;
    };

    // Static vertex buffer wrapper
    struct vertex_buffer {
        vertex_attribute attributes[ATTRIBUTE_ENUM_MAX] = {};
        // The offset of the *entry*, not of the 0x16 chunk.
        u16 vertex_size = 0;
        u32 buffer_size = 0;
        const void* buffer = nullptr;
        gl_obj vbo = 0;
        gl_obj vao = 0;
        gl_obj color_texture = 0;
        gl_obj normal_texture = 0;

        bool active = true; // Whether to render this mesh
        bool wireframe = false;

        bool initialized = false;

        // Constructor
        // Check the [initialized] field to see if it failed
        bool setup() noexcept;
        // Destructor
        void destroy() noexcept;

        /// @brief Upload/update the GPU-side vertex buffer.
        ///
        /// @param buf The vertex buffer to upload
        /// @param size The size of the vertex buffer
        bool upload_vertex_buf(const void* buf, u32 size) noexcept;

        /// @brief Upload the current vertex format settings to OpenGL
        bool apply_attributes() const noexcept;
    };

    struct mesh_instance;

    struct mesh {
        std::vector<vertex_buffer> gl_vertbufs;
        std::vector<index_buffer> idxbufs;
        std::vector<glm::mat4> inv_bind_pose;
        std::vector<s32> joint_parents;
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
