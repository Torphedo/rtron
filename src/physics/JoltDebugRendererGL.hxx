#pragma once
#include <Jolt/Jolt.h>
#include <Jolt/Core/Core.h>
#include <Jolt/Renderer/DebugRenderer.h>
#include <glm/mat4x4.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <common/int.h>

// OpenGL implementation of the Jolt debug renderer
class JoltDebugRendererGL : public JPH::DebugRenderer {
    gl_obj shader = 0;
    gl_obj vao = 0;
    bool initialized = false;

    // Interface implementation
    virtual void DrawLine(JPH::RVec3Arg inFrom, JPH::RVec3Arg inTo, JPH::ColorArg inColor);
    virtual void DrawTriangle(JPH::RVec3Arg inV1, JPH::RVec3Arg inV2, JPH::RVec3Arg inV3, JPH::ColorArg inColor, ECastShadow inCastShadow = ECastShadow::Off);
    virtual Batch CreateTriangleBatch(const Triangle *inTriangles, int inTriangleCount);
    virtual Batch CreateTriangleBatch(const Vertex *inVertices, int inVertexCount, const JPH::uint32 *inIndices, int inIndexCount);
    virtual void DrawGeometry(JPH::RMat44Arg inModelMatrix, const JPH::AABox &inWorldSpaceBounds, float inLODScaleSq, JPH::ColorArg inModelColor, const GeometryRef &inGeometry, ECullMode inCullMode = ECullMode::CullBackFace, ECastShadow inCastShadow = ECastShadow::On, EDrawMode inDrawMode = EDrawMode::Solid);

    // Unimplemented
    virtual void DrawText3D(JPH::RVec3Arg inPosition, const JPH::string_view &inString, JPH::ColorArg inColor = JPH::Color::sWhite, float inHeight = 0.5f);

    // Helper methods

    /// Upload projection/view & model matrices
    void uploadUniforms(const float* modelT);

    /// Draw a single triangle or line
    /// @param verts An array of 3D positions
    /// @param count The number of positions (must be 2 or 3)
    /// @param color The color to draw with
    /// @param mode GL_LINES or GL_TRIANGLES
    void DrawPrimitive(const JPH::RVec3Arg* verts, u32 count, JPH::ColorArg color, u32 mode);

public:
    void teardown();

    JoltDebugRendererGL();
    virtual ~JoltDebugRendererGL() {
        if (initialized) {
            teardown();
        }
    }

    glm::mat4 projView = glm::identity<glm::mat4>();
};
