#pragma once
#include <list>
#include <vector>

#include "rtron_opengl.hxx"
#include "action/action.hxx"
#include "brushmap/brushmap_file.hxx"

namespace rtron {
    struct main {
        action::map actions;

        render_context ctx = render_context(1920, 1080);
        std::list<rtron::mesh> meshes;
        std::vector<rtron::mesh_instance> instances;
        brushmap map;

        void register_binds();

        main() {
            register_binds();
        }

        void update();

        /// @brief Do all rendering, including multiple portal passes
        void render();

        /// @brief Render the world with an extra world space transform
        ///
        /// This function doesn't do any portal rendering. The extra transform
        /// can be used to render the world as seen through a portal.
        /// @param portal_xform A world space transform, applied after the model
        /// transform but before the view/projection.
        void render_scene(glm::mat4 portal_xform = glm::identity<glm::mat4>(), glm::mat4 lightxform = glm::identity<glm::mat4>());

        void render_scene_prepassed(glm::mat4 portal_xform = glm::identity<glm::mat4>());
    };
}