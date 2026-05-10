#include "wavefront.hxx"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

void obj_get_info(const char* txt, s32& out_vert_count, s32& out_idx_count, bool& out_has_uvs) {
    assert(txt != nullptr);
    u16 vert_count = 0;
    u16 idx_count = 0;
    bool has_uvs = false;

    const char* line = txt;
    while (*line != 0x00) {
        // Find end of line (NUL or newline)
        const char* line_end = strchr(line, '\n');
        if (!line_end) {
            break;
        }

        if (line[0] != '#') {
            // Faces
            if (strncmp(line, "f ", 2) == 0) {
                // Each face requires 3 indices
                idx_count += 3;
            }
            // Vertex position
            if (strncmp(line, "v ", 2) == 0) {
                vert_count++;
            }
            // vt == vertex texture coordinate
            if (strncmp(line, "vt ", 3) == 0) {
                has_uvs = true;
            }
        }

        // Advance to next line
        line = line_end + 1;
    }

    out_has_uvs = has_uvs;
    out_vert_count = vert_count;
    out_idx_count = idx_count;
}

parsed_obj obj_load(const char* text) {
    parsed_obj out;
    obj_get_info(text, out.vert_count, out.idx_count, out.has_uvs);

    u16* indices = (u16*)calloc(1, out.idx_count * sizeof(*indices));
    glm::vec3* positions = (glm::vec3*)calloc(1, out.vert_count * sizeof(*positions));
    glm::vec2* texcoords = (glm::vec2*)calloc(1, out.vert_count * sizeof(*texcoords));
    glm::vec3* normals = (glm::vec3*)calloc(1, out.vert_count * sizeof(*texcoords));
    if (!positions || !indices) {
        free(indices);
        free(positions);
        free(texcoords);
        return out;
    }

    u32 idx_i = 0; // Pos in index buffer
    u32 pos_i = 0; // Pos in positions array
    u32 uv_i = 0;  // Pos in UV array
    u32 normal_i = 0;  // Pos in normal array
    const char* line = text;
    while (*line != 0x00) {
        // Find end of line (NUL or newline)
        const char* line_end = strchr(line, '\n');
        if (!line_end) {
            break;
        }

        if (line[0] != '#') {
            // Faces
            if (strncmp(line, "f ", 2) == 0) {

                u16 slash_count = 0;
                for (const char* temp = line; temp < line_end; temp++) {
                    slash_count += (*temp == '/');
                }

                u16 idx_temp[3] = {};
                if (slash_count > 0 && slash_count <= 3) {
                    u16 temp[3] = {};
                    sscanf(line, "f %hd/%hd %hd/%hd %hd/%hd",
                           &idx_temp[0], &temp[0], &idx_temp[1], &temp[1], &idx_temp[2], &temp[2]);
                }

                sscanf(line, "f %hd %hd %hd", &idx_temp[0], &idx_temp[1], &idx_temp[2]);

                for (u16 idx : idx_temp) {
                    // OBJ indices start @ 1
                    indices[idx_i++] = idx - 1;
                }
            }

            // Vertex position
            if (strncmp(line, "v ", 2) == 0) {
                glm::vec3 pos = {};
                sscanf(line, "v %f %f %f", &pos.x, &pos.y, &pos.z);
                positions[pos_i++] = pos;
            }

            // vt == vertex texture coordinate
            if (strncmp(line, "vt ", 3) == 0) {
                glm::vec2 uv = {};
                sscanf(line, "vt %f %f", &uv.x, &uv.y);
                texcoords[uv_i++] = uv;
            }

            // vn == vertex texture coordinate
            if (strncmp(line, "vn ", 3) == 0) {
                glm::vec3 normal = {};
                sscanf(line, "vn %f %f %f", &normal.x, &normal.y, &normal.z);
                normals[normal_i++] = normal;
            }
        }

        // Advance to next line
        line = line_end + 1;
    }

    out.indices = indices;
    out.positions = positions;
    out.texcoords = texcoords;
    out.normals = normals;

    if (normal_i == 0) {
        free(out.normals);
        out.normals = nullptr;
    }

    return out;
}
