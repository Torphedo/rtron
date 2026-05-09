#pragma once
#include <vector>
#include <glm/mat4x4.hpp>
#include <common/int.h>

namespace rtron {
    // Static skinning information (the hierarchy and bind pose)
    struct armature {
        // The struct is named armature because if it was named "skeleton", we
        // couldn't use that as a variable/field name.

        // The transform of each joint in the bind pose
        std::vector<glm::mat4> bind_pose = {glm::identity<glm::mat4>()};;
        std::vector<glm::mat4> inv_bind_pose = {glm::identity<glm::mat4>()};
        std::vector<s32> parents = {0};
    };
}