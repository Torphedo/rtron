#include "JoltDebugRendererGL.hxx"
#include <glad/glad.h>
#include <common/int.h>
#include <common/gl/shader.h>
#include <rtron_opengl.hxx>

struct BatchContext : public JPH::RefTarget<BatchContext>, public JPH::RefTargetVirtual {
    bool indexed;
    gl_obj vbo;
    gl_obj ibo;
    u32 vertSize;
    u32 vertCount;

    virtual void AddRef() override { ++mRefCount; }
    virtual void Release() override { if (--mRefCount == 0) delete this; }
private:
    JPH::atomic<JPH::uint32> mRefCount = 0;
};

static const vertex_attribute attributes[ATTRIBUTE_ENUM_MAX] = {
    { offsetof(JPH::DebugRenderer::Vertex, mPosition), DATA_TYPE_FLOAT, 3, false, true, },
    { offsetof(JPH::DebugRenderer::Vertex, mUV), DATA_TYPE_FLOAT, 2, false, true, },
    { offsetof(JPH::DebugRenderer::Vertex, mNormal), DATA_TYPE_FLOAT, 3, false, true, },

    // This slot is normally for tangents in our system, but we'll hijack it for
    // color since attribute positions are arbitrary
    { offsetof(JPH::DebugRenderer::Vertex, mColor), DATA_TYPE_U8, 4, false, true, },
};

const char* vertSource = R"(#version 330
layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec2 a_texcoord;
layout (location = 2) in vec3 a_normal;
layout (location = 3) in vec4 a_color;

uniform mat4 projViewT;
uniform mat4 modelT;

out VS_OUT {
    vec2 texcoord;
    vec3 normal;
    vec4 color;
}vs_out;

void main() {
    vec4 total_pos = vec4(a_pos, 1.0);
    mat4 pvm = projViewT * modelT;

    gl_Position = pvm * total_pos;
    vs_out.normal = a_normal;
    vs_out.texcoord = a_texcoord;
    vs_out.color = a_color;
}
)";

const char* fragSource = R"(
#version 330 core
out vec4 fragment_rgba;

in VS_OUT {
    vec2 texcoord;
    vec3 normal;
    vec4 color;
}fs_in;

void main() {
    fragment_rgba = vec4(fs_in.color.rgb, 1);
}
)";

JoltDebugRendererGL::JoltDebugRendererGL() {
    shader = program_compile_src(vertSource, fragSource);
    if (!shader_link_check(shader)) {
        printf("Failed to compile debug renderer shader!\n");
        return;
    }
    JPH::DebugRenderer::sInstance = this;
    JPH::DebugRenderer::Initialize();

    glCreateVertexArrays(1, &vao);
    rtron::apply_attributes(vao, attributes);
    initialized = true;
}

void JoltDebugRendererGL::teardown() {
    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(shader);
    initialized = false;
}

void JoltDebugRendererGL::DrawPrimitive(const JPH::RVec3Arg* verts, u32 count, JPH::ColorArg color, u32 mode) {
    JPH::DebugRenderer::Vertex vbuf[3] = {};
    for (u32 i = 0; i < count; i++) {
        verts[i].StoreFloat3(&vbuf[i].mPosition);
        vbuf[i].mColor = color;
    }

    gl_obj vbo = 0;
    glCreateBuffers(1, &vbo);
    glNamedBufferStorage(vbo, sizeof(*vbuf) * count, vbuf, 0);

    glBindVertexArray(vao);
    glVertexArrayVertexBuffer(vao, 0, vbo, 0, sizeof(*vbuf));

    glUseProgram(shader);
    const auto blankT = glm::identity<glm::mat4>();
    uploadUniforms((const float*)&blankT);
    glDrawArrays(mode, 0, 3);


    glUseProgram(0);
    glBindVertexArray(0);
    glDeleteBuffers(1, &vbo);
}

void JoltDebugRendererGL::DrawLine(JPH::RVec3Arg inFrom, JPH::RVec3Arg inTo, JPH::ColorArg inColor) {
    const JPH::RVec3Arg verts[] = {inFrom, inTo};
    DrawPrimitive(verts, 2, inColor, GL_LINES);
}

void JoltDebugRendererGL::DrawTriangle(JPH::RVec3Arg inV1, JPH::RVec3Arg inV2, JPH::RVec3Arg inV3, JPH::ColorArg inColor, ECastShadow inCastShadow) {
    const JPH::RVec3Arg verts[] = {inV1, inV2, inV3};
    DrawPrimitive(verts, 3, inColor, GL_TRIANGLES);
}

JoltDebugRendererGL::Batch JoltDebugRendererGL::CreateTriangleBatch(const Triangle *inTriangles, int inTriangleCount) {
    BatchContext* batch = new BatchContext();
    if (!batch) {
        return nullptr;
    }

    batch->vertSize = sizeof(Vertex);
    batch->vertCount = inTriangleCount * 3;
    const u32 vertbufSize = batch->vertSize * batch->vertCount;

    // Upload vertices
    glCreateBuffers(1, &batch->vbo);
    glNamedBufferStorage(batch->vbo, vertbufSize, inTriangles, 0);

    return batch;
}

JoltDebugRendererGL::Batch JoltDebugRendererGL::CreateTriangleBatch(const Vertex *inVertices, int inVertexCount, const JPH::uint32 *inIndices, int inIndexCount) {
    BatchContext* batch = new BatchContext();
    if (!batch) {
        return nullptr;
    }
    batch->vertSize = sizeof(Vertex);
    batch->vertCount = inIndexCount;
    batch->indexed = true;
    const u32 vertbufSize = batch->vertSize * inVertexCount;

    // Upload vertices
    glCreateBuffers(1, &batch->vbo);
    glNamedBufferStorage(batch->vbo, vertbufSize, inVertices, 0);

    glCreateBuffers(1, &batch->ibo);
    glNamedBufferStorage(batch->ibo, inIndexCount * sizeof(*inIndices), inIndices, 0);
    return batch;
}

void JoltDebugRendererGL::DrawGeometry(JPH::RMat44Arg inModelMatrix, const JPH::AABox &inWorldSpaceBounds, float inLODScaleSq, JPH::ColorArg inModelColor, const GeometryRef &inGeometry, ECullMode inCullMode, ECastShadow inCastShadow, EDrawMode inDrawMode) {
    // Figure out which LOD to use
    const LOD* lod = inGeometry->mLODs.data();

    // lod = &inGeometry->GetLOD(Vec3(mCameraPos), inWorldSpaceBounds, inLODScaleSq);

    // Prepare OpenGL state

    // TODO: These do not properly respect the previous GL state
    const int oldFillMode = GL_FILL;
    const int oldCullMode = GL_BACK;
    const bool oldCullSetting = true;

    const int fillMode = (inDrawMode == EDrawMode::Solid) ? GL_FILL : GL_LINE;
    if (inDrawMode == EDrawMode::Wireframe) {
        inCullMode = ECullMode::Off;
    }

    switch (inCullMode) {
    case ECullMode::CullBackFace: glCullFace(GL_BACK); break;
    case ECullMode::CullFrontFace: glCullFace(GL_FRONT); break;
    case ECullMode::Off: glDisable(GL_CULL_FACE); break;
    }

    glPolygonMode(GL_FRONT_AND_BACK, fillMode);

    // Shader setup
    glUseProgram(shader);
    uploadUniforms((const float*)&inModelMatrix);

    // Draw the batch
    const auto* batch = (const BatchContext*)lod->mTriangleBatch.GetPtr();
    glBindVertexArray(vao);
    glVertexArrayVertexBuffer(vao, 0, batch->vbo, 0, batch->vertSize);
    if (batch->indexed) {
        glVertexArrayElementBuffer(vao, batch->ibo);
        glDrawElements(GL_TRIANGLES, batch->vertCount, GL_UNSIGNED_INT, NULL);
    } else {
        glDrawArrays(GL_TRIANGLES, 0, batch->vertCount);
    }

    // Clean up
    glBindVertexArray(0);
    glUseProgram(0);

    glPolygonMode(GL_FRONT_AND_BACK, oldFillMode);
    if (oldCullSetting) {
        glEnable(GL_CULL_FACE);
    } else {
        glDisable(GL_CULL_FACE);
    }

    glCullFace(oldCullMode);
}

void JoltDebugRendererGL::DrawText3D(JPH::RVec3Arg inPosition, const JPH::string_view &inString, JPH::ColorArg inColor, float inHeight) {
    // Unimplemented
}

void JoltDebugRendererGL::uploadUniforms(const float* modelT) {
    const u32 u_projView = glGetUniformLocation(shader, "projViewT");
    glUniformMatrix4fv(u_projView, 1, false, (const float*)&projView);

    if (modelT) {
        const u32 u_model = glGetUniformLocation(shader, "modelT");
        glUniformMatrix4fv(u_model, 1, false, modelT);
    }
}