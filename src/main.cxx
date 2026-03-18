#include <cstdio>
#include <common/logging.h>
#include <common/file.h>
#include <list>

#include "rtron_opengl.hxx"
#include "action/input.hxx"
#include "render_context.hxx"
#include "window_bootstrap.hxx"
#include "assets.hxx"

glm::vec3 positions[] = {
    glm::vec3(10.3, 10.3, 1),
    glm::vec3(200.2, 100.2, 1),
    glm::vec3(10.5, 100.2, 1),
};

u16 indices[] = {
    0, 1, 2,
};

parsed_obj obj = {
    .vert_count = ARRAY_SIZE(positions),
    .idx_count = ARRAY_SIZE(indices),
    .indices = indices,
    .positions = positions,
};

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

    meshes.push_back(mesh_from_parsed_obj(obj));
    instances.emplace_back(meshes.back());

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

    rtron::mesh gltf_test;
    load_mesh_from_gltf("Untitled.glb", gltf_test);
    for (auto& vbuf : gltf_test.gl_vertbufs) {
        vbuf.setup();
    }
    meshes.push_back(gltf_test);
    instances.emplace_back(meshes.back());

    meshes.back().idxbufs.back().draw_outline = true;

    glfwSwapInterval(1);

    while (!glfwWindowShouldClose(ctx.window)) {
        action::input_begin_frame(ctx.window);

        char title[256] = {0};
        sprintf(title, "RenderTron 9000 [%ux%u]", gl_width, gl_height);
        glfwSetWindowTitle(ctx.window, title);

        ctx.update(ctx.window);

        ctx.bind();
        for (const rtron::mesh_instance& inst : instances) {
            inst.render(ctx);
        }
        ctx.unbind();

        glfwSwapBuffers(ctx.window);
        glfwPollEvents();
        action::input_end_frame();
    }

    return 0;
}
