#include <glad/glad.h>
#include "canvas.hxx"
#include <physfs.h>
#include <common/logging.h>

#include "canvas_file.hxx"
#include "util/scope_timer.hxx"

#include <render_context.hxx>

void render_map(const canvas_map& map, const camera& cam, render_context& ctx, glm::mat4 portal_xform) {
    for (const brushdef& brush : map.brushes) {
        assert(brush.type == BRUSH_RECT);
        const canvas_material& mat = map.materials[brush.material_id];

        const glm::mat4 proj_view = cam.proj_view();
        if (mat.type == MATERIAL_COLOR) {
            ctx.draw_cube(brush.origin, brush.extent, mat.color, proj_view * portal_xform);
        } else {
            assert(false && "Unsupported material!");
        }

        glBindVertexArray(0);
        glUseProgram(0);
    }
}

bool save_map(const canvas_map& map, const char* path) {
    double elapsed;
    scope_timer timer(elapsed);

    PHYSFS_File* f = PHYSFS_openWrite(path);
    if (!f) {
        LOG_MSG(error, "Unable to open output file '%s'\n", path);
        return false;
    }

    canvas_headerv1 header;
    header.num_materials = map.materials.size();
    header.num_brushes = map.brushes.size();
    header.num_portals = map.portals.size();

    const u32 materials_size = sizeof(canvas_mat_header) * header.num_materials;
    const u32 brushes_size = sizeof(brushdef) * header.num_brushes;
    const u32 portals_size = sizeof(portaldef) * header.num_portals;

    header.materials_offset = sizeof(header);
    header.brushes_offset = header.materials_offset + materials_size;
    header.portals_offset = header.brushes_offset + brushes_size;

    PHYSFS_writeBytes(f, &header, sizeof(header));

    // Material format differs slightly on disk
    PHYSFS_seek(f, header.materials_offset);
    for (const canvas_material& mat : map.materials) {
        canvas_mat_header mat_header(mat);
        PHYSFS_writeBytes(f, &mat_header, sizeof(mat_header));
    }

    PHYSFS_seek(f, header.brushes_offset);
    PHYSFS_writeBytes(f, map.brushes.data(), brushes_size);
    PHYSFS_seek(f, header.portals_offset);
    PHYSFS_writeBytes(f, map.portals.data(), portals_size);

    PHYSFS_close(f);

    LOG_MSG(info, "Saved '%s' in %lfms\n", path, timer.current_elapsed());
    return true;
}

bool load_map(const char* path, canvas_map& mapOut) {
    double elapsed;
    scope_timer timer(elapsed);

    PHYSFS_File* f = PHYSFS_openRead(path);
    if (!f) {
        LOG_MSG(error, "Unable to open input file '%s'\n", path);
        return false;
    }

    canvas_headerv1 header = {};
    PHYSFS_readBytes(f, &header, sizeof(header));
    if (header.version > FMAP_CURRENT_VERSION) {
        LOG_MSG(error, "The map file is too new (this build supports up to v%d, the file is v%d).\n", FMAP_CURRENT_VERSION, header.version);
        LOG_MSG(error, "Unable to load map file '%s'\n", path);
        PHYSFS_close(f);
        return false;
    }

    const u32 brushes_size = sizeof(brushdef) * header.num_brushes;
    const u32 portals_size = sizeof(portaldef) * header.num_portals;
    mapOut.materials.resize(header.num_materials);
    mapOut.brushes.resize(header.num_brushes);
    mapOut.portals.resize(header.num_portals);

    PHYSFS_seek(f, header.materials_offset);
    for (u32 i = 0; i < header.num_materials; i++) {
        canvas_mat_header mat = {};
        PHYSFS_readBytes(f, &mat, sizeof(mat));
        mapOut.materials[i] = mat.to_runtime_material();
    }

    PHYSFS_seek(f, header.brushes_offset);
    PHYSFS_readBytes(f, mapOut.brushes.data(), brushes_size);

    PHYSFS_seek(f, header.portals_offset);
    PHYSFS_readBytes(f, mapOut.portals.data(), portals_size);

    PHYSFS_close(f);

    LOG_MSG(info, "Loaded '%s' in %lfms\n", path, timer.current_elapsed());
    return true;
}