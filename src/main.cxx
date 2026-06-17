#include <cstdio>
#include <physfs.h>
#include <transcoder/basisu_transcoder.h>

#include <common/logging.h>

#include "rtron_opengl.hxx"
#include "action/input.hxx"
#include "brushmap/brushmap_file.hxx"
#include "window_bootstrap.hxx"
#include "assets.hxx"
#include "rtron.hxx"
#include "util/scope_timer.hxx"

using namespace action;

int main(int argc, char** argv) {
    printf("Starting virtual filesystem...\n");
    PHYSFS_init(argv[0]);
    PHYSFS_mount(PHYSFS_getBaseDir(), NULL, false);
    PHYSFS_setWriteDir(PHYSFS_getBaseDir());

    printf("Starting KTX2 texture transcoder...\n");
    basist::basisu_transcoder_init();

    rtron::main state;
    if (!state.ctx.initialized) {
        LOG_MSG(error, "Failed to initialize rendering context!\n");
        return EXIT_FAILURE;
    }

    if (!load_map("basic.fmap", state.map)) {
        LOG_MSG(error, "Failed to open map!\n");
        // return EXIT_FAILURE;
    }

    double load_time = 0;
    for (u32 i = 1; i < argc; i++) {
        scope_timer timer(load_time, true);
        const char* path = argv[i];
        load_mesh_from_gltf(path, state.meshes, state.instances, state.ctx);
    }
    LOG_MSG(debug, "Spent %.2lfms loading GLTF file(s).\n", load_time * 1000);
    LOG_MSG(debug, "Spent %.2lfms calculating bounding boxes.\n", global_timers["calcAABB"] * 1000);
    LOG_MSG(debug, "Spent %.2lfms loading all textures.\n", global_timers["load_textures"] * 1000);
    LOG_MSG(debug, "Spent %.2lfms decoding with STBI.\n", global_timers["stbiDecode"] * 1000);
    LOG_MSG(debug, "Spent %.2lfms transcoding KTX2 textures.\n", global_timers["transcode_ktx2"] * 1000);
    LOG_MSG(debug, "Spent %.2lfms uploading DDS textures.\n", global_timers["load_dds"] * 1000);
    LOG_MSG(debug, "Spent %.2lfms generating mipmaps for KTX2 textures.\n", global_timers["mipmap_ktx2"] * 1000);

    glfwSwapInterval(1);

    double frameTimes[20] = {};
    u32 frameTimeIdx = 0;

    while (!glfwWindowShouldClose(state.ctx.window)) {
        frameTimes[frameTimeIdx++] = global_timers["frameTimeSwap"];
        frameTimeIdx %= ARRAY_SIZE(frameTimes);

        double avg = 0;
        for (double time : frameTimes) {
            avg += time;
        }
        avg /= double(ARRAY_SIZE(frameTimes));
        const double fps = 1.0 / avg;

        char title[256] = {0};
        sprintf(title, "RTRON9K %.0lfFPS [%ux%u]", fps, gl_width, gl_height);
        glfwSetWindowTitle(state.ctx.window, title);

        global_timers.clear();

        scope_timer swapTimer("frameTimeSwap");
        {
            scope_timer frameTimer("frameTimeNoSwap");

            {
                scope_timer timer("updatePhase");
                glfwPollEvents();
                action::input_begin_frame(state.ctx.window);
                state.update();
            } // End update phase

            state.render();

            action::input_end_frame();
        } // End frame

        // print_timings();
        glfwSwapBuffers(state.ctx.window);
    }

    state.teardown();
    PHYSFS_deinit();
    return 0;
}
