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
    /// @brief Upload an index buffer to OpenGL
    /// @param indices The index buffer
    /// @param num_indices The number of indices
    /// @return The OpenGL GL_ELEMENT_ARRAY_BUFFER object
    gl_obj upload_index_buffer(const void* indices, u32 num_indices);

    /// Set the vertex format of a VBO and attach it to a VAO
    /// @param vertex_size The size of each vertex
    /// @param attributes The vertex attribute descriptions
    void apply_attributes(gl_obj vao, gl_obj vbo, u32 vertex_size, vertex_attribute attributes[ATTRIBUTE_ENUM_MAX]);

    // A static mesh, analagous to a GLTF primitive.
    struct primitive {
        vertex_attribute attributes[ATTRIBUTE_ENUM_MAX] = {};
        gl_obj vbo = 0;
        gl_obj vao = 0;
        gl_obj idxbuf = 0;
        gl_obj color_texture = 0;
        gl_obj normal_texture = 0;
        u16 vertex_size = 0;
        u32 num_indices = 0;
        u16 joint_idx = 0;
        u32 vertbuf_size = 0;

        bool active = true; // Whether to render this mesh
        bool outline = false;

        bool initialized = false;

        /// @brief Constructor
        ///
        /// Before calling this, fill out the vertex attributes and vertex size.
        /// Check the [initialized] field to see if it failed.
        /// @param vertbuf_size The size in bytes of each vertex
        /// @param indices The index buffer
        /// @return
        bool setup(u32 vertbuf_size, const u16* indices, u32 num_indices) noexcept;

        /// @brief Map the GPU vertex buffer into CPU-visible memory
        void* mapVertbuf() const noexcept;

        /// @brief Unmap the region mapped by @ref mapVertbuf()
        void unmapVertbuf() const noexcept;

        /// @brief Destroy all OpenGL resources
        void destroy() noexcept;
    };

    struct mesh_instance;

    // A (potentailly skinned) static object made up of 1 or more primitive meshes
    // Analagous to a GLTF mesh.
    struct mesh {
        std::vector<primitive> primitives;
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
        std::vector<glm::mat4> anim_pose = {glm::identity<glm::mat4>()};
        std::vector<glm::mat4> skin_pose = {glm::identity<glm::mat4>()};
        const rtron::mesh& mesh;

        glm::mat4 transform(u32 joint_idx) const noexcept;
        void update_animation(u32 anim_id, float delta_time) noexcept;
        void update_skinning(u32 anim_id, float delta_time) noexcept;
        void render(render_context &ctx, glm::mat4 portal_xform) const noexcept;

        explicit mesh_instance(const rtron::mesh& mesh, glm::mat4 xform = glm::identity<glm::mat4>());
    };
}
