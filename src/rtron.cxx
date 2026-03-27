#include "rtron.hxx"

void rtron::main::update() {
    ctx.update(ctx.window);
    if (rising_edge(action::KEY_S) && action::input.control) {
        save_map(map, "basic.fmap");
    }

    for (rtron::mesh_instance& inst : instances) {
        inst.update_animation(0, ctx.delta_time);
        inst.update_skinning(0, ctx.delta_time);
    }
}

void rtron::main::render_scene(glm::mat4 portal_xform) {
    ctx.bind();
    for (rtron::mesh_instance& inst : instances) {
        inst.render(ctx, portal_xform);
    }
    render_map(map, ctx.cam, ctx, portal_xform);
    ctx.unbind();
}
