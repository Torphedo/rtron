#include "rtron.hxx"
#include "util/scope_timer.hxx"
#include "util/math.hxx"
#include "util/util.hxx"
#include "window_bootstrap.hxx"
#include <glm/gtx/quaternion.hpp>

#include <Jolt/Jolt.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>

void JoltInit(rtron::main& state) {
    scope_timer timer("joltInit");
    JPH::RegisterDefaultAllocator();

    // Register built-in and/or custom physics types with the factory system,
    // and inform the CollisionDispatch class of all custom collision handlers
    JPH::Factory::sInstance = new JPH::Factory();
    JPH::RegisterTypes();

    const u32 maxBodies = 64 * 1024;
    const u32 maxBodyPairs = maxBodies;
    const u32 maxContactConstraints = maxBodies / 4;
    state.jolt.Init(maxBodies, 0, maxBodyPairs, maxContactConstraints, state.broad_phase_layer_interface, state.object_vs_broadphase_layer_filter, state.object_vs_object_layer_filter);

    // Create a simple test shape (copied from example code)
    auto& IBody = state.jolt.GetBodyInterface();

    // Create the settings for the collision volume (the shape).
    // Note that for simple shapes (like boxes) you can also directly construct a BoxShape.
    JPH::BoxShapeSettings floor_shape_settings(JPH::Vec3(10.0f, 1.0f, 10.0f));
    floor_shape_settings.SetEmbedded(); // A ref counted object on the stack (base class RefTarget) should be marked as such to prevent it from being freed when its reference count goes to 0.

    // Create the shape
    JPH::ShapeSettings::ShapeResult floor_shape_result = floor_shape_settings.Create();
    JPH::ShapeRefC floor_shape = floor_shape_result.Get(); // We don't expect an error here, but you can check floor_shape_result for HasError() / GetError()

    // Create the settings for the body itself. Note that here you can also set other properties like the restitution / friction.
    JPH::BodyCreationSettings floor_settings(floor_shape, JPH::RVec3(0.0, -5.0, 0.0), JPH::Quat::sIdentity(), JPH::EMotionType::Static, Layers::NON_MOVING);

    JPH::BodyCreationSettings floor_settings2(floor_shape, JPH::RVec3(0.0, 100.0, 0.0), JPH::Quat::sIdentity(), JPH::EMotionType::Dynamic, Layers::MOVING);

    // Create the actual rigid body
    JPH::Body *floor = IBody.CreateBody(floor_settings); // Note that if we run out of bodies this can return nullptr
    JPH::Body* floor2 = IBody.CreateBody(floor_settings2); // Note that if we run out of bodies this can return nullptr

    // Add it to the world
    IBody.AddBody(floor->GetID(), JPH::EActivation::DontActivate);
    IBody.AddBody(floor2->GetID(), JPH::EActivation::Activate);
}

void JoltLoop(const bool* active, JPH::JobSystem* jobSys, JPH::PhysicsSystem* sys) {
    JPH::TempAllocatorImpl tempAlloc(10 * 1024 * 1024);
    while (*active) {
        double elapsed = 0;
        {
            scope_timer timer(elapsed);
            sys->Update(rtron::PHYS_STEP, 1, &tempAlloc, jobSys);
        }
        const double sleepTime = ((double)rtron::PHYS_STEP - elapsed) * 1000.0;
        // printf("Jolt update took %.2lfms, sleeping for %.2lfms\n", elapsed * 1000, sleepTime);
        std::this_thread::sleep_for(std::chrono::milliseconds((int)sleepTime));
    }
    printf("Exiting Jolt thread\n");
    fflush(stdout);
}

rtron::main::main() {
    register_binds();

    printf("Starting Jolt physics engine...");
    JoltInit(*this);
    printf(" finished in %.2lfms\n", global_timers["joltInit"] * 1000);
    joltThread = std::thread(JoltLoop, &joltActive, &joltThreadPool, &jolt);
}

void rtron::main::teardown() {
    joltActive = false;
    joltThread.join();
    joltDebugRender.teardown();
}

void rtron::main::register_binds() {
    actions["newPortal"] = action::bind(action::KEY_P);
    actions["newBrush"] = action::bind(action::KEY_B);

    actions["saveMap"] = action::bind(action::KEY_S, action::MOD_CONTROL);
}

void rtron::main::update() {
    ctx.update(ctx.window);
    for (rtron::mesh_instance& inst : instances) {
        inst.update_animation(0, ctx.delta_time);
        inst.update_skinning(0, ctx.delta_time);
    }

    if (actions["saveMap"].rising_edge()) {
        save_map(map, "basic.fmap");
    }

    if (actions["newBrush"].rising_edge()) {
        map.brushes.emplace_back(BRUSH_RECT);
    }

    if (actions["newPortal"].rising_edge()) {
        map.portals.emplace_back(ctx.cam.eye(), ctx.cam.eye() + glm::vec3(5, 0, 0));
    }

    if (action::rising_edge(action::MOUSE_RIGHT)) {
        const glm::vec3 dir = ctx.cam.facing();
        const glm::vec3 origin = ctx.cam.eye();
        for (u32 i = 0; i < map.brushes.size(); i++) {
            const brushdef& brush = map.brushes[i];
            if (brush_raycast(brush, origin, dir)) {
                map.selected_brush = i;
            }
        }
    }

    // Allow for moving brushes around
    glm::vec2 scroll_delta = action::input.scroll - action::prev_input.scroll;
    const glm::vec3 forward_axis = nearest_axis(ctx.cam.facing());
    const glm::vec3 side_axis = nearest_axis(ctx.cam.right());

    if (!map.brushes.empty()) {
        brushdef &b = map.brushes.at(map.selected_brush);

        // Scale instead of moving if a modifier is held
        glm::vec3 &target_vector = (action::input.control) ? b.extent : b.origin;
        if (action::input.alt) {
            scroll_delta *= 0.2f;
            glm::mat4 xform = glm::identity<glm::mat4>();
            xform = glm::rotate(xform, scroll_delta.x, forward_axis);
            xform = glm::rotate(xform, scroll_delta.y, side_axis);
            b.rotation = glm::quat(xform) * b.rotation;
        } else {
            // Apply the edit
            target_vector += (forward_axis * scroll_delta.y) - (side_axis * scroll_delta.x);
        }
    }
}

void rtron::main::culledDrawOrder(glm::mat4 projView) {
    // Instance IDs sortable by depth
    struct InstanceDepthEntry {
        float depth;
        u32 idx;
        operator float() {
            return depth; // Sort by depth
        }
        InstanceDepthEntry(float depth, u32 idx) : depth(depth), idx(idx) { }
    };
    std::vector<InstanceDepthEntry> depthEntries;

    for (u32 i = 0; i < instances.size(); i++) {
        rtron::mesh_instance& inst = instances[i];
        bool canSkip = true;
        glm::mat4 modelT = inst.xform;
        const rtron::mesh& mesh = inst.mesh;

        float avgDepth = 0;
        for (const rtron::primitive& prim : mesh.primitives) {
            const bool culled = !aabbFrustum(prim.aabb, ctx.frustum_planes);
            if (!culled) {
                canSkip = false;
                break; // Give up on this instance, it can't be culled completely
            }
            const glm::vec4 pos = glm::vec4(prim.aabb.center(), 1.0f);
            avgDepth += (projView * pos).z;
        }

        if (!canSkip) {
            avgDepth /= mesh.primitives.size();
            depthEntries.emplace_back(avgDepth, i);
        }
    }

    std::sort(depthEntries.begin(), depthEntries.end());
    drawOrder.clear();
    for (const auto& entry : depthEntries) {
        drawOrder.push_back(entry.idx);
    }

    printf("Culled draw order has %ld objects\n", drawOrder.size());
}

void rtron::main::render_scene(bool depthOnly) {
    glBindTextureUnit(2, ctx.shadowmap_depth.depth_tex);
    for (auto idx : drawOrder) {
        instances[idx].render(ctx, depthOnly);
    }
    render_map(map, ctx.cam, ctx, depthOnly);
}

void rtron::main::render() {
    scope_timer overallTimer("renderAllPasses");
    static const bool doFXAA = 1;
    const glm::mat4& projT = ctx.cam.proj_matrix();
    const glm::mat4& viewT = ctx.cam.view_matrix();
    const glm::mat4& projView = projT * viewT;
    joltDebugRender.projView = projView;

    JPH::BodyManager::DrawSettings settings;
    settings.mDrawBoundingBox = true;
    settings.mDrawCenterOfMassTransform = true;
    settings.mDrawShapeColor = JPH::BodyManager::EShapeColor::ShapeTypeColor;
    settings.mDrawShapeWireframe = true;

    brush_light light;
    if (!map.lights.empty()) {
        light = map.lights[0];
    }
    light.normal = glm::normalize(glm::vec3(2.10710, 12.50710, 1.0));
    // light.normal = glm::vec3(0.70710, 0.70710, 0.70710);
    light.pos = glm::vec3(10, 70, 0);

    light.normal = glm::vec3(0.70710, 0.70710, 0.70710);
    light.pos = -light.pos;

    ctx.uniforms.lightpos = glm::vec4(light.pos, 0);
    ctx.uniforms.lightdir = glm::vec4(light.normal, 0);

    // Shadow mapping pass
    camera persp_cam = ctx.cam;
    persp_cam.far *= 0.1f;
    const float depthMax = persp_cam.far;
    const float depthRange = (depthMax - persp_cam.near);
    const float depthStep = depthRange / SHADOW_CASCADES;
    const float minNear = persp_cam.near;

    ctx.set_shader(ctx.depth_only_shader);
    ctx.shadowmap_depth.clearDepth(1.0);
    ctx.shadowmap_depth.bind();
    ctx.uniforms.cascade_depths[0] = minNear;

    for (u32 i = 1; i < ARRAY_SIZE(ctx.uniforms.cascade_depths); i++) {
        const float linear = float(i) / float(SHADOW_CASCADES);
        ctx.uniforms.cascade_depths[i] = depthRange * pow(linear, 4.0);
    }

    for (u32 i = 0; i < ARRAY_SIZE(ctx.uniforms.lightxforms); i++) {
        scope_timer timer("renderShadowmap");
        persp_cam.near = ctx.uniforms.cascade_depths[i];
        persp_cam.far = ctx.uniforms.cascade_depths[i + 1];

        const glm::mat4 perspProjView = persp_cam.proj_view();
        const glm::vec3 center = frustum_center(perspProjView);
        const glm::vec3 lookTarget = center - light.normal;
        const glm::mat4 lightView = glm::lookAt(center, lookTarget, camera_up);
        const glm::mat4 lightProj = ortho_frustum_bound(perspProjView, lightView);
        const glm::mat4 lightProjView = lightProj * lightView;

        calc_frustum_planes(lightProjView, ctx.frustum_planes);
        culledDrawOrder(lightProjView);
        glUniformMatrix4fv(ctx.uniform_view, 1, GL_FALSE, (float*)&lightView);
        glUniformMatrix4fv(ctx.uniform_proj, 1, GL_FALSE, (float*)&lightProj);

        glViewport(i * ctx.shadowmap_size, 0, ctx.shadowmap_size, ctx.shadowmap_size);
        ctx.uniforms.lightxforms[i] = lightProjView;

        render_scene(true);
    }
    ctx.shadowmap_depth.unbind();

    // Everything we'll need is calculated, this can upload while we render other stuff
    ctx.upload_ubo();
    ctx.upload_camera_state();


    if (doFXAA) {
        ctx.main_target.bind();
    }

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    static const u8 MASK_ENTRANCE = 0xFF;
    static const u8 MASK_EXIT = 0x7F;

    culledDrawOrder(projView);

    // Depth pre-pass
    if (depthPrePass) {
        scope_timer timer("renderDepthPrePass");
        glColorMask(0, 0, 0, 0);
        render_scene(true);
        jolt.DrawBodies(settings, &joltDebugRender);
    }

    // Add portal quads to the depth & stencil buffer
    if (!map.portals.empty()) {
        scope_timer timer("renderPortalStencilingPass");
        glEnable(GL_STENCIL_TEST);
        glStencilFunc(GL_ALWAYS, 0xFF, 0xFF);
        glStencilOp(GL_ZERO, GL_KEEP, GL_REPLACE);
        ctx.set_shader(ctx.plane_depth_shader);
        ctx.upload_camera_state();
        for (const portaldef &portal : map.portals) {
            const portal_endpoint& source = portal.source;
            const portal_endpoint& target = portal.target;
            const glm::vec3 color(0, 0, 0);

            glStencilFunc(GL_ALWAYS, MASK_ENTRANCE, 0xFF);
            ctx.draw_plane(source.pos, portal.extent, source.normal, color);

            glStencilFunc(GL_ALWAYS, MASK_EXIT, 0xFF);
            ctx.draw_plane(target.pos, portal.extent, target.normal, color);
        }
        glDisable(GL_STENCIL_TEST);
    }

    // Draw the scene normally
    {
        scope_timer colorTimer("renderColorPass");
        // Final render, now with 0 overdraw
        if (depthPrePass) {
            glColorMask(1, 1, 1, 1);
            glDepthMask(0);
            glDepthFunc(GL_LEQUAL);
        }
        jolt.DrawBodies(settings, &joltDebugRender);
        ctx.set_shader(ctx.diffuse_shader);
        ctx.upload_camera_state();

        render_scene();
        if (depthPrePass) {
            glDepthMask(1);
        }
    }

    // Draw portal contents
    if (!map.portals.empty()) {
        scope_timer timer("renderWorldPortalPass");
        glEnable(GL_STENCIL_TEST);
        glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
        for (const portaldef &portal: map.portals) {
            // Fill the stencil buffer where the portal plane is
            const portal_endpoint &source = portal.source;
            const portal_endpoint &target = portal.target;

            // Only draw in the area filled by the portal plane
            glClear(GL_DEPTH_BUFFER_BIT);
            glStencilFunc(GL_EQUAL, MASK_ENTRANCE, 0xFF);
            glm::mat4 portalView = viewT * calc_portal_xform(source, target);
            glUniformMatrix4fv(ctx.uniform_view, 1, GL_FALSE, (float*)&portalView);
            render_scene();

            glStencilFunc(GL_EQUAL, MASK_EXIT, 0xFF);
            portalView = viewT * calc_portal_xform(target, source);
            glUniformMatrix4fv(ctx.uniform_view, 1, GL_FALSE, (float*)&portalView);
            render_scene();
        }
        glDisable(GL_STENCIL_TEST);
    }

    /*
    ctx.set_shader(ctx.cube_depth_shader);
    ctx.upload_camera_state();
    ctx.main_target.set_wireframe(true);
    glBindVertexArray(ctx.primitive_vao);
    glUniform3f(ctx.uniform_color, 1, 1, 1);
    for (const auto& inst : instances) {
        glm::mat4 modelT = inst.xform;
        const rtron::mesh& mesh = inst.mesh;
        for (const rtron::primitive& prim : mesh.primitives) {
            const glm::vec3 pos = prim.aabb.center();
            const glm::vec3 scale = prim.aabb.max - prim.aabb.min;
            glm::mat4 xform = glm::translate(modelT, pos);
            xform = glm::scale(xform, scale);

            glUniformMatrix4fv(ctx.uniform_model, 1, GL_FALSE, (float*)&xform);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }
    }
    ctx.main_target.set_wireframe(false);
    */


    if (doFXAA) {
        ctx.main_target.unbind();
    }

    if (doFXAA) {
        glDisable(GL_DEPTH_TEST);
        glUseProgram(ctx.fxaa_shader);
        glBindVertexArray(ctx.primitive_vao);
        glBindTextureUnit(0, ctx.main_target.color_tex);
        glBindTextureUnit(1, ctx.main_target.depth_tex);
        glUniform2f(glGetUniformLocation(ctx.fxaa_shader, "invScreenSize"), 1.0f / gl_width, 1.0f / gl_height);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glEnable(GL_DEPTH_TEST);
    }
}
