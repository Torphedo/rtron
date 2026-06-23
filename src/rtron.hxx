#pragma once
#include <list>
#include <vector>
#include <Jolt/Jolt.h>
#include <Jolt/Core/JobSystemThreadPool.h>

#include "rtron_opengl.hxx"
#include "action/action.hxx"
#include "brushmap/brushmap_file.hxx"
#include "window_bootstrap.hxx"
#include "physics/JoltLayers.hxx"
#include "physics/JoltDebugRendererGL.hxx"

namespace rtron {
    static float PHYS_STEP = 1.0f / 60.0f;

    struct main {
        action::map actions;

        bool depthPrePass = false;
        render_context ctx = render_context(1920, 1080);
        std::list<rtron::mesh> meshes;
        std::vector<rtron::mesh_instance> instances;
        std::vector<u32> drawOrder; // Index buffer for what meshes to draw when
        brushmap map;

        // Jolt physics state
        std::thread joltThread;
        bool joltActive = true; // Set false to shut down Jolt control thread
        JPH::JobSystemThreadPool joltThreadPool = JPH::JobSystemThreadPool(64, 64);
        JPH::PhysicsSystem jolt;
        JoltDebugRendererGL joltDebugRender;

        // Mapping table from object layer to broadphase layer
        BPLayerInterfaceImpl broad_phase_layer_interface;

        // Filters object vs broadphase layers
        ObjectVsBroadPhaseLayerFilterImpl object_vs_broadphase_layer_filter;

        // Filters object vs object layers
        ObjectLayerPairFilterImpl object_vs_object_layer_filter;

        main();

        void teardown();

        void register_binds();

        void update();

        void culledDrawOrder(glm::mat4 projView);

        /// @brief Do all rendering, including multiple portal passes
        void render();

        /// @brief Render the world with an extra world space transform
        ///
        /// This function doesn't do any portal rendering. The extra transform
        /// can be used to render the world as seen through a portal.
        /// @param portal_xform A world space transform, applied after the model
        /// transform but before the view/projection.
        void render_scene(bool depthOnly = false);
    };
}