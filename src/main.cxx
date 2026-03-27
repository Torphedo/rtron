#include <cstdio>
#include <common/logging.h>
#include <physfs.h>

#include "rtron_opengl.hxx"
#include "action/input.hxx"
#include "brushmap/brushmap_file.hxx"
#include "render_context.hxx"
#include "window_bootstrap.hxx"
#include "assets.hxx"
#include "rtron.hxx"
#include "util/scope_timer.hxx"

using namespace action;

void do_all_render_passes(rtron::main& state) {
    scope_timer overallTimer("renderAllPasses");
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    render_context &ctx = state.ctx;
    const brushmap &map = state.map;
    // Fill *only* the stencil buffer where the portal planes are
    {
        scope_timer timer("renderPortalStencilingPass");
        glEnable(GL_STENCIL_TEST);
        portal_start_stenciling();
        const glm::mat4 proj_view = ctx.cam.proj_view();
        for (const portaldef &portal: map.portals) {
            const portal_endpoint &source = portal.source;
            const portal_endpoint &target = portal.target;
            const glm::vec3 color(0, 0, 0);
            ctx.draw_plane(source.pos, portal.extent, source.normal, color, proj_view);
            ctx.draw_plane(target.pos, portal.extent, target.normal, color, proj_view);
        }
        portal_stop_stenciling();
    }

    // Draw the scene normally
    {
        scope_timer timer("renderWorldFirstPass");
        glDisable(GL_STENCIL_TEST);
        state.render_scene();
    }

    // Draw portal contents
    scope_timer timer("renderWorldPortalPass");
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_EQUAL, 0xFF, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    for (const portaldef& portal : map.portals) {
        // Fill the stencil buffer where the portal plane is
        const portal_endpoint& source = portal.source;
        const portal_endpoint& target = portal.target;

        // Only draw in the area filled by the portal plane
        glClear(GL_DEPTH_BUFFER_BIT);
        const glm::mat4 portal_xform = calc_portal_xform(source, target);
        state.render_scene(portal_xform);
    }
}

int main(int argc, char** argv) {
    PHYSFS_init(argv[0]);
    PHYSFS_mount(PHYSFS_getBaseDir(), NULL, false);
    PHYSFS_setWriteDir(PHYSFS_getBaseDir());

    rtron::main state;
    if (!state.ctx.initialized) {
        LOG_MSG(error, "Failed to initialize rendering context!\n");
        return EXIT_FAILURE;
    }

    if (!load_map("basic.fmap", state.map)) {
        LOG_MSG(error, "Failed to open map!\n");
        return EXIT_FAILURE;
    }

    for (u32 i = 1; i < argc; i++) {
        const char* path = argv[i];
        load_mesh_from_gltf(path, state.meshes, state.instances, state.ctx);
    }

    glfwSwapInterval(1);

    while (!glfwWindowShouldClose(state.ctx.window)) {
        {
            scope_timer frameTimer("frameTimeNoSwap");

            {
                scope_timer timer("updatePhase");
                char title[256] = {0};
                sprintf(title, "RenderTron 9000 [%ux%u]", gl_width, gl_height);
                glfwSetWindowTitle(state.ctx.window, title);

                glfwPollEvents();
                action::input_begin_frame(state.ctx.window);
                state.update();
            } // End update phase
            {
                scope_timer timer("renderPhase");
                do_all_render_passes(state);
            } // End render phase

            action::input_end_frame();
        } // End frame

        print_timings();
        glfwSwapBuffers(state.ctx.window);
    }

    PHYSFS_deinit();
    return 0;
}
