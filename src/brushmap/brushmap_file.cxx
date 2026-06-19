#include "assets.hxx"
#include "brushmap_file.hxx"
#include "textures.hxx"
#include <physfs.h>

#include <common/logging.h>
#include <util/scope_timer.hxx>

bool save_map(const brushmap& map, const char* path) {
    double elapsed;
    scope_timer timer(elapsed);

    PHYSFS_File* f = PHYSFS_openWrite(path);
    if (!f) {
        LOG_MSG(error, "Unable to open output file '%s'\n", path);
        return false;
    }

    brushmap_headerv1 header;
    header.num_materials = map.materials.size();
    header.num_brushes = map.brushes.size();
    header.num_portals = map.portals.size();
    header.num_lights = map.lights.size();

    const u32 materials_size = sizeof(brush_mat_header) * header.num_materials;
    const u32 brushes_size = sizeof(brushdef) * header.num_brushes;
    const u32 portals_size = sizeof(portaldef) * header.num_portals;
    const u32 lights_size = sizeof(brush_light) * header.num_portals;

    header.materials_offset = sizeof(header);
    header.brushes_offset = header.materials_offset + materials_size;
    header.portals_offset = header.brushes_offset + brushes_size;
    header.lights_offset = header.portals_offset + portals_size;

    PHYSFS_writeBytes(f, &header, sizeof(header));

    // Material format differs slightly on disk
    PHYSFS_seek(f, header.materials_offset);
    for (const brush_material& mat : map.materials) {
        brush_mat_header mat_header(mat);
        PHYSFS_writeBytes(f, &mat_header, sizeof(mat_header));
    }

    PHYSFS_seek(f, header.brushes_offset);
    PHYSFS_writeBytes(f, map.brushes.data(), brushes_size);
    PHYSFS_seek(f, header.portals_offset);
    PHYSFS_writeBytes(f, map.portals.data(), portals_size);
    PHYSFS_seek(f, header.lights_offset);
    PHYSFS_writeBytes(f, map.lights.data(), lights_size);

    PHYSFS_close(f);

    LOG_MSG(info, "Saved '%s' in %lfms\n", path, timer.current_elapsed());
    return true;
}

bool check_reasonable_offsets(const brushmap_headerv1& header, u32 filesize) {
    const u32 materials_end = (header.materials_offset + header.materials_size());
    const u32 brushes_end = (header.brushes_offset + header.brushes_size());
    const u32 portals_end = (header.portals_offset + header.portals_size());
    const u32 lights_end = (header.lights_offset + header.lights_size());

    const bool bad_mats = materials_end > filesize;
    const bool bad_brushes = brushes_end > filesize;
    const bool bad_portals = portals_end > filesize;
    const bool bad_lights = lights_end > filesize;
#define OFFSET_WARNING_MSG " array goes from offset 0x%X to 0x%X, which exceeds the filesize (0x%X)\n"

    if (bad_mats) {
        LOG_MSG(warning, "Material" OFFSET_WARNING_MSG, header.materials_offset, materials_end, filesize);
    }
    if (bad_brushes) {
        LOG_MSG(warning, "Brush" OFFSET_WARNING_MSG, header.brushes_offset, brushes_end, filesize);
    }
    if (bad_portals) {
        LOG_MSG(warning, "Portal" OFFSET_WARNING_MSG, header.portals_offset, portals_end, filesize);
    }
    if (bad_lights) {
        LOG_MSG(warning, "Light" OFFSET_WARNING_MSG, header.portals_offset, portals_end, filesize);
    }
#undef OFFSET_WARNING_MSG

    return !(bad_mats || bad_brushes || bad_portals || bad_lights);
}

bool load_runtime_material(brush_material& mat) {
    if (mat.type == MATERIAL_INVALID || mat.type == MATERIAL_COLOR) {
        return true;
    }
    assert(mat.type == MATERIAL_TEXTURED && "This code needs updating when you add new material types!");

    mat.albedo = load_texture_physfs(mat.albedo_path, "", true).upload();
    if (mat.albedo == 0) {
        LOG_MSG(error, "Unable to load color texture '%s'!\n", mat.albedo_path);
        return false;
    } else {
        LOG_MSG(info, "Loaded color texture '%s'\n", mat.albedo_path);
    }

    mat.normal = load_texture_physfs(mat.normal_path, "", true).upload();
    if (mat.normal == 0) {
        LOG_MSG(error, "Unable to load normal map '%s'!\n", mat.normal_path);
        glDeleteTextures(1, &mat.albedo);
        return false;
    } else {
        LOG_MSG(info, "Loaded normal map '%s'\n", mat.normal_path);
    }

    mat.loaded = true;
    return true;
}

bool load_map(const char* path, brushmap& mapOut) {
    double elapsed;
    scope_timer timer(elapsed);

    PHYSFS_File* f = PHYSFS_openRead(path);
    if (!f) {
        LOG_MSG(error, "Unable to open input file '%s'\n", path);
        return false;
    }
    const s64 size = PHYSFS_fileLength(f);

    if (false) {
        failWithClose:
        PHYSFS_close(f);
        fail:

        LOG_MSG(error, "Failed to load the map file '%s'\n", path);
        return false;
    }

    brushmap_headerv1 header = {};
    PHYSFS_readBytes(f, &header, sizeof(header));
    if (header.oldest_compatible_version > header.version) {
        LOG_MSG(error, "The map is v%d, but claims to be backwards compatible with v%d (which is impossible).\n", header.version, header.oldest_compatible_version);
        goto failWithClose;
    }

    if (header.version < FMAP_OLDEST_VERSION) {
        LOG_MSG(error, "Map file is too old (this build only loads v%d and newer, the map is v%d).\n", FMAP_OLDEST_VERSION, header.version);
        goto failWithClose;
    }

    const bool forward_compat = (header.oldest_compatible_version <= FMAP_CURRENT_VERSION);
    const bool map_newer = (header.version > FMAP_CURRENT_VERSION);
    if (map_newer) {
        if (forward_compat) {
            LOG_MSG(warning, "Loading v%d map in forward compatibility mode as a v%d map.\n", header.version, FMAP_CURRENT_VERSION);
        } else {
            LOG_MSG(error, "Map file is too new (this build supports up to v%d, the map is v%d).\n", FMAP_CURRENT_VERSION, header.version);
            goto failWithClose;
        }
    }

    if (!check_reasonable_offsets(header, size)) {
        LOG_MSG(error, "Possibly invalid/corrupt map file '%s' can't be loaded.\n", path);
        goto failWithClose;
    }

    mapOut.materials.resize(header.num_materials);
    mapOut.brushes.resize(header.num_brushes);
    mapOut.portals.resize(header.num_portals);

    PHYSFS_seek(f, header.materials_offset);
    for (u32 i = 0; i < header.num_materials; i++) {
        brush_mat_header mat = {};
        PHYSFS_readBytes(f, &mat, sizeof(mat));
        mapOut.materials[i] = mat.to_runtime_material();
        if (!load_runtime_material(mapOut.materials[i])) {
            LOG_MSG(error, "Error loading material %d!\n", i);
            goto failWithClose;
        }
    }

    PHYSFS_seek(f, header.brushes_offset);
    for (u32 i = 0; i < header.num_brushes; i++) {
        const u32 read_size = sizeof(brushdef);
        PHYSFS_readBytes(f, &mapOut.brushes[i], read_size);
    }

    PHYSFS_seek(f, header.portals_offset);
    PHYSFS_readBytes(f, mapOut.portals.data(), header.portals_size());

    PHYSFS_seek(f, header.lights_offset);
    PHYSFS_readBytes(f, mapOut.lights.data(), header.lights_size());

    PHYSFS_close(f);

    LOG_MSG(debug, "Loaded %d material(s), %d brush(es), and %d portal(s)\n", header.num_materials, header.num_brushes, header.num_portals);
    LOG_MSG(info, "Loaded '%s' in %lfms\n", path, timer.current_elapsed());
    return true;
}
