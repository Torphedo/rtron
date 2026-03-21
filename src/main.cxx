#include <cstdio>
#include <common/logging.h>
#include <common/file.h>
#include <list>

#include "rtron_opengl.hxx"
#include "action/input.hxx"
#include "canvas/canvas.hxx"
#include "render_context.hxx"
#include "window_bootstrap.hxx"
#include "assets.hxx"

rtron::mesh mesh_from_parsed_obj(const parsed_obj& o) {
    rtron::vertex_buffer vbuf;
    vbuf.vertex_size = 12;
    vbuf.attributes[ATTRIBUTE_POSITION] = {
        .type = DATA_TYPE_FLOAT,
        .components = 3,
        .exists = true,
    };
    vbuf.buffer = o.positions;
    vbuf.buffer_size = vbuf.vertex_size * o.vert_count;
    vbuf.setup();

    rtron::mesh mesh;
    mesh.idxbufs.emplace_back(o.indices, o.idx_count);
    mesh.gl_vertbufs.push_back(vbuf);

    return mesh;
}

int main(int argc, char** argv) {
    render_context ctx(gl_width, gl_height);
    if (!ctx.initialized) {
        LOG_MSG(error, "Failed to initialize rendering context!\n");
        return EXIT_FAILURE;
    }

    std::list<rtron::mesh> meshes;
    std::vector<rtron::mesh_instance> instances;
    canvas_map map;
    {
        init_map(map);
        canvas_material& mat = map.materials.emplace_back();
        mat.color = glm::vec3(1, 0, 0);
        mat.type = MATERIAL_COLOR;
        brushdef& brush = map.brushes.emplace_back();
        brush.origin = glm::vec3(3, 5, 2);
        brush.extent = glm::vec3(3, 5, 2);
    }

    for (u32 i = 1; i < argc; i++) {
        const char* path = argv[i];
        char* txt = (char*)file_load(path);
        if (!txt) {
            LOG_MSG(error, "Failed to load OBJ file '%s'!\n", path);
            continue;
        }

        const parsed_obj o = obj_load(txt);
        free(txt);

        meshes.push_back(mesh_from_parsed_obj(o));
        instances.emplace_back(meshes.back());
    }

    load_mesh_from_gltf("OPFPLuffyDressRosa.glb", meshes, instances, ctx);

    meshes.back().idxbufs.back().draw_outline = true;

    glfwSwapInterval(1);

    while (!glfwWindowShouldClose(ctx.window)) {
        action::input_begin_frame(ctx.window);
        glfwPollEvents();

        char title[256] = {0};
        sprintf(title, "RenderTron 9000 [%ux%u]", gl_width, gl_height);
        glfwSetWindowTitle(ctx.window, title);

        ctx.update(ctx.window);

        ctx.bind();
        for (rtron::mesh_instance& inst : instances) {
            inst.update_animation(0, ctx.delta_time);
            inst.update_skinning(0, ctx.delta_time);
            inst.render(ctx);
        }
        ctx.unbind();
        render_map(map, ctx.cam, ctx);

        glfwSwapBuffers(ctx.window);
        action::input_end_frame();
    }

    return 0;
}
