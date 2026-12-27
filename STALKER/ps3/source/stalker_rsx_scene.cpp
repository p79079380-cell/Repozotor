#include <math.h>
#include <string.h>
#include <rsx/rsx.h>
#include "stalker_rsx_scene.h"
#include "stalker_color_vpo.h"
#include "stalker_color_fpo.h"

static gcmContextData *s_context = NULL;
static u32 s_width = 0, s_height = 0;
static rsxVertexProgram *s_vp = (rsxVertexProgram *)stalker_color_vpo;
static rsxFragmentProgram *s_fp = (rsxFragmentProgram *)stalker_color_fpo;
static void *s_vp_code = NULL;
static void *s_fp_code = NULL;
static u32 *s_fp_buffer = NULL;
static u32 s_fp_offset = 0;
static float *s_vertices = NULL;
static u16 *s_indices = NULL;
static u32 s_vertex_offset = 0;
static u32 s_index_offset = 0;
static rsxProgramConst *s_tint = NULL;
static int s_ready = 0;

s32 stalker_rsx_scene_init(gcmContextData *context, u32 width, u32 height)
{
    u32 vp_size = 0, fp_size = 0;
    s_context = context;
    s_width = width;
    s_height = height;
    rsxVertexProgramGetUCode(s_vp, &s_vp_code, &vp_size);
    rsxFragmentProgramGetUCode(s_fp, &s_fp_code, &fp_size);
    if (!s_context || !s_vp_code || !s_fp_code || !vp_size || !fp_size) return -1;

    s_fp_buffer = (u32 *)rsxMemalign(64, fp_size);
    s_vertices = (float *)rsxMemalign(128, sizeof(float) * 9);
    s_indices = (u16 *)rsxMemalign(128, sizeof(u16) * 3);
    if (!s_fp_buffer || !s_vertices || !s_indices) {
        stalker_rsx_scene_shutdown();
        return -2;
    }

    memcpy(s_fp_buffer, s_fp_code, fp_size);
    if (rsxAddressToOffset(s_fp_buffer, &s_fp_offset) != 0 ||
        rsxAddressToOffset(s_vertices, &s_vertex_offset) != 0 ||
        rsxAddressToOffset(s_indices, &s_index_offset) != 0) {
        stalker_rsx_scene_shutdown();
        return -3;
    }

    s_tint = rsxFragmentProgramGetConst(s_fp, "tint");
    if (!s_tint) {
        stalker_rsx_scene_shutdown();
        return -4;
    }

    s_indices[0] = 0;
    s_indices[1] = 1;
    s_indices[2] = 2;
    s_ready = 1;
    return 0;
}

void stalker_rsx_scene_draw(f32 angle)
{
    if (!s_ready) return;

    const float base[3][2] = {
        {0.0f, 0.62f}, {-0.48f, -0.42f}, {0.48f, -0.42f}
    };
    const float c = cosf(angle);
    const float sn = sinf(angle);
    for (int i = 0; i < 3; ++i) {
        s_vertices[i * 3] = base[i][0] * c - base[i][1] * sn;
        s_vertices[i * 3 + 1] = base[i][0] * sn + base[i][1] * c;
        s_vertices[i * 3 + 2] = 0.0f;
    }

    const float scale[4] = {
        (float)s_width * 0.5f, (float)s_height * -0.5f, 0.5f, 0.0f
    };
    const float offset[4] = {
        (float)s_width * 0.5f, (float)s_height * 0.5f, 0.5f, 0.0f
    };
    rsxSetViewport(s_context, 0, 0, (u16)s_width, (u16)s_height,
                   0.0f, 1.0f, scale, offset);
    rsxSetScissor(s_context, 0, 0, (u16)s_width, (u16)s_height);
    rsxSetDepthTestEnable(s_context, GCM_FALSE);
    rsxSetDepthWriteEnable(s_context, 0);
    rsxSetShadeModel(s_context, GCM_SHADE_MODEL_SMOOTH);

    rsxBindVertexArrayAttrib(s_context, GCM_VERTEX_ATTRIB_POS, 0,
        s_vertex_offset, sizeof(float) * 3, 3,
        GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
    rsxLoadVertexProgram(s_context, s_vp, s_vp_code);
    const float tint[4] = {0.20f, 0.82f, 0.48f, 1.0f};
    rsxSetFragmentProgramParameter(s_context, s_fp, s_tint, tint,
        s_fp_offset, GCM_LOCATION_RSX);
    rsxLoadFragmentProgramLocation(s_context, s_fp, s_fp_offset, GCM_LOCATION_RSX);
    rsxDrawIndexArray(s_context, GCM_TYPE_TRIANGLES, s_index_offset,
        3, GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX);
}

void stalker_rsx_scene_shutdown(void)
{
    if (s_vertices) rsxFree(s_vertices);
    if (s_indices) rsxFree(s_indices);
    if (s_fp_buffer) rsxFree(s_fp_buffer);
    s_vertices = NULL;
    s_indices = NULL;
    s_fp_buffer = NULL;
    s_fp_offset = s_vertex_offset = s_index_offset = 0;
    s_tint = NULL;
    s_context = NULL;
    s_width = s_height = 0;
    s_ready = 0;
}
