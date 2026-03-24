#include "rtron.hxx"

void rtron::main::render_scene(glm::mat4 portal_xform) {
    ctx.bind();
    for (rtron::mesh_instance& inst : instances) {
        inst.update_animation(0, ctx.delta_time);
        inst.update_skinning(0, ctx.delta_time);
        inst.render(ctx, portal_xform);
    }
    ctx.unbind();
    render_map(map, ctx.cam, ctx, portal_xform);
}
