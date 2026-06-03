#include "rtron.hxx"
#include "util/scope_timer.hxx"
#include "util/math.hxx"
#include "window_bootstrap.hxx"
#include <glm/gtx/quaternion.hpp>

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

void rtron::main::render_scene(glm::mat4 portal_xform, bool depthOnly) {
    brush_light light;
    if (!map.lights.empty()) {
        light = map.lights[0];
    }
    light.normal = glm::vec3(0.70710, 0.70710, 0.70710);
    light.pos = -light.pos;

    glUniform3f(ctx.uniform_lightpos, light.pos.x, light.pos.y, light.pos.z);
    glUniform3f(ctx.uniform_lightdir, light.normal.x, light.normal.y, light.normal.z);
    glBindTextureUnit(2, ctx.shadowmap_depth.depth_tex);
    for (rtron::mesh_instance& inst : instances) {
        inst.render(ctx, portal_xform, depthOnly);
    }
    render_map(map, ctx.cam, ctx, portal_xform);
}

void rtron::main::render() {
    scope_timer overallTimer("renderAllPasses");
    static const bool doFXAA = 1;

    if (doFXAA) {
        ctx.main_target.bind();
    }

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    static const u8 MASK_ENTRANCE = 0xFF;
    static const u8 MASK_EXIT = 0x7F;

    // Depth pre-pass
    {
        scope_timer timer("renderDepthPrePass");
        glColorMask(0, 0, 0, 0);
        ctx.set_shader(ctx.depth_only_shader);
        ctx.upload_camera_state();
        render_scene(glm::identity<glm::mat4>(), true);
    }

    // Add portal quads to the depth & stencil buffer
    {
        scope_timer timer("renderPortalStencilingPass");
        glEnable(GL_STENCIL_TEST);
        portal_start_stenciling();
        const glm::mat4 proj = ctx.cam.proj_matrix();
        const glm::mat4 view = ctx.cam.view_matrix();
        for (const portaldef &portal: map.portals) {
            const portal_endpoint& source = portal.source;
            const portal_endpoint& target = portal.target;
            const glm::vec3 color(0, 0, 0);

            glStencilFunc(GL_ALWAYS, MASK_ENTRANCE, 0xFF);
            ctx.draw_plane(source.pos, portal.extent, source.normal, color);

            glStencilFunc(GL_ALWAYS, MASK_EXIT, 0xFF);
            ctx.draw_plane(target.pos, portal.extent, target.normal, color);
        }
        portal_stop_stenciling();
        glDisable(GL_STENCIL_TEST);
    }
    if (doFXAA) {
        ctx.main_target.unbind();
    }

    // Render shadow map
    brush_light light;
    if (!map.lights.empty()) {
        light = map.lights[0];
    }
    light.normal = glm::normalize(glm::vec3(2.10710, 12.50710, 1.0));
    light.pos = glm::vec3(10, 70, 0);

    // Shadow mapping pass
    ctx.shadowmap_depth.clearDepth(1.0);
    camera persp_cam = ctx.cam;
    const float depthRange = (persp_cam.far - persp_cam.near);
    const float depthStep = (persp_cam.far - persp_cam.near) / SHADOW_CASCADES;
    const float minNear = persp_cam.near;

    ctx.shadowmap_depth.bind();
    glm::mat4 light_xforms[SHADOW_CASCADES];
    float cascade_depths[SHADOW_CASCADES + 1] = {minNear};

    for (u32 i = 1; i < ARRAY_SIZE(cascade_depths); i++) {
        const float linear = i * (1.0f / SHADOW_CASCADES);
        cascade_depths[i] = depthRange * pow(linear, 1.4);
    }

    for (u32 i = 0; i < SHADOW_CASCADES; i++) {
        persp_cam.near = cascade_depths[i];
        persp_cam.far = cascade_depths[i + 1];

        const glm::mat4 projView = persp_cam.proj_view();
        const glm::vec3 center = frustum_center(projView);
        const glm::vec3 lookTarget = center - light.normal;
        const glm::mat4 lightView = glm::lookAt(center, lookTarget, camera_up);
        const glm::mat4 lightProj = ortho_frustum_bound(projView, lightView);

        glUniformMatrix4fv(ctx.uniform_view, 1, GL_FALSE, (float*)&lightView);
        glUniformMatrix4fv(ctx.uniform_proj, 1, GL_FALSE, (float*)&lightProj);

        glViewport(i * ctx.shadowmap_size, 0, ctx.shadowmap_size, ctx.shadowmap_size);
        light_xforms[i] = lightProj * lightView;
        render_scene(glm::identity<glm::mat4>(), true);
    }

    ctx.shadowmap_depth.unbind();

    // Draw the scene normally
    if (doFXAA) {
        ctx.main_target.bind();
    }
    {
        glDisable(GL_STENCIL_TEST);

        // Final render, now with 0 overdraw
        glColorMask(1, 1, 1, 1);
        glDepthMask(0);
        glDepthFunc(GL_LEQUAL);
        ctx.set_shader(ctx.diffuse_shader);
        ctx.upload_camera_state();

        glUniformMatrix4fv(ctx.uniform_lightxform, SHADOW_CASCADES, GL_FALSE, (float*)&light_xforms);
        glUniform1fv(ctx.uniform_cascade_depths, SHADOW_CASCADES, cascade_depths);
        render_scene(glm::identity<glm::mat4>());
        glDepthMask(1);
    }


    // Draw portal contents
    scope_timer timer("renderWorldPortalPass");
    glEnable(GL_STENCIL_TEST);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    for (const portaldef& portal : map.portals) {
        // Fill the stencil buffer where the portal plane is
        const portal_endpoint& source = portal.source;
        const portal_endpoint& target = portal.target;

        // Only draw in the area filled by the portal plane
        glClear(GL_DEPTH_BUFFER_BIT);
        glStencilFunc(GL_EQUAL, MASK_ENTRANCE, 0xFF);
        glm::mat4 portal_xform = calc_portal_xform(source, target);
        render_scene(portal_xform);

        glStencilFunc(GL_EQUAL, MASK_EXIT, 0xFF);
        portal_xform = calc_portal_xform(target, source);
        render_scene(portal_xform);
    }
    glDisable(GL_STENCIL_TEST);
    if (doFXAA) {
        ctx.main_target.unbind();
    }

    if (doFXAA) {
        glDisable(GL_DEPTH_TEST);
        glUseProgram(ctx.fxaa_shader);
        glBindVertexArray(ctx.primitive_vao);
        glBindTextureUnit(0, ctx.main_target.color_tex);
        glBindTextureUnit(1, ctx.main_target.depth_tex);
        glUniform2f(glGetUniformLocation(ctx.fxaa_shader, "screenSize"), gl_width, gl_height);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glBindVertexArray(0);
        glUseProgram(0);
        glEnable(GL_DEPTH_TEST);
    }
}
