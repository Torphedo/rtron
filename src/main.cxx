#include <cstdio>
#include <common/logging.h>
#include <list>
#include <physfs.h>

#include "rtron_opengl.hxx"
#include "action/input.hxx"
#include "canvas/canvas.hxx"
#include "render_context.hxx"
#include "window_bootstrap.hxx"
#include "assets.hxx"

void render_scene(render_context& ctx, canvas_map& map, std::vector<rtron::mesh_instance>& instances, glm::mat4 portal_xform) {
    ctx.bind();
    for (rtron::mesh_instance& inst : instances) {
        inst.update_animation(0, ctx.delta_time);
        inst.update_skinning(0, ctx.delta_time);
        inst.render(ctx, portal_xform);
    }
    ctx.unbind();
    render_map(map, ctx.cam, ctx, portal_xform);
}

void do_all_render_passes(render_context& ctx, canvas_map& map, std::vector<rtron::mesh_instance>& instances) {

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    // Fill *only* the stencil buffer where the portal planes are
    glEnable(GL_STENCIL_TEST);
    portal_start_stenciling();
    const glm::mat4 proj_view = ctx.cam.proj_view();
    for (portaldef& portal : map.portals) {
        const portal_endpoint& source = portal.source;
        const portal_endpoint& target = portal.target;
        const glm::vec3 color(0, 0, 0);
        ctx.draw_plane(source.pos, portal.extent, source.normal, color, proj_view);
        ctx.draw_plane(target.pos, portal.extent, target.normal, color, proj_view);
    }
    portal_stop_stenciling();

    // Draw the scene normally
    glDisable(GL_STENCIL_TEST);
    render_scene(ctx, map, instances, glm::identity<glm::mat4>());

    // Draw portal contents
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_EQUAL, 0xFF, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    for (portaldef& portal : map.portals) {
        // Fill the stencil buffer where the portal plane is
        const portal_endpoint& source = portal.source;
        const portal_endpoint& target = portal.target;

        // Only draw in the area filled by the portal plane
        glClear(GL_DEPTH_BUFFER_BIT);
        const glm::mat4 portal_xform = calc_portal_xform(source, target);
        render_scene(ctx, map, instances, portal_xform);
    }

}

int main(int argc, char** argv) {
    PHYSFS_init(argv[0]);
    PHYSFS_mount(PHYSFS_getBaseDir(), NULL, false);

    render_context ctx(gl_width, gl_height);
    if (!ctx.initialized) {
        LOG_MSG(error, "Failed to initialize rendering context!\n");
        return EXIT_FAILURE;
    }
    glEnable(GL_STENCIL_TEST);
    glStencilMask(0xFF); // Enable stencil writes

    std::list<rtron::mesh> meshes;
    std::vector<rtron::mesh_instance> instances;
    canvas_map map;
    {
        canvas_material& mat = map.materials.emplace_back();
        mat.color = glm::vec3(1, 0, 0);
        mat.type = MATERIAL_COLOR;
        brushdef& brush = map.brushes.emplace_back();
        brush.origin = glm::vec3(3, 5, 2);
        brush.extent = glm::vec3(3, 5, 2);
    }

    // A basic test portal
    {
        portaldef& p = map.portals.emplace_back();
        p.source.pos = glm::vec3(3, 5, 0);
        p.target.pos = glm::vec3(-5, 0, 0);
        p.target.normal = glm::vec3(0, 0, 1);
    }

    for (u32 i = 1; i < argc; i++) {
        const char* path = argv[i];
        load_mesh_from_gltf(path, meshes, instances, ctx);
    }

    load_mesh_from_gltf("OPFPLuffyDressRosa.glb", meshes, instances, ctx);
    meshes.back().idxbufs.back().draw_outline = true;

    glfwSwapInterval(1);

    while (!glfwWindowShouldClose(ctx.window)) {
        char title[256] = {0};
        sprintf(title, "RenderTron 9000 [%ux%u]", gl_width, gl_height);
        glfwSetWindowTitle(ctx.window, title);

        action::input_begin_frame(ctx.window);
        glfwPollEvents();
        ctx.update(ctx.window);

        do_all_render_passes(ctx, map, instances);

        glfwSwapBuffers(ctx.window);
        action::input_end_frame();
    }

    PHYSFS_deinit();
    return 0;
}
