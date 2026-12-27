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

#define STALKER_MESH_VERTEX_COUNT 8
#define STALKER_MESH_INDEX_COUNT 36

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
    s_vertices = (float *)rsxMemalign(128,
        sizeof(float) * STALKER_MESH_VERTEX_COUNT * 3);
    s_indices = (u16 *)rsxMemalign(128,
        sizeof(u16) * STALKER_MESH_INDEX_COUNT);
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

    /* Twelve triangles form a closed cube. No external model assets are used. */
    static const u16 cube_indices[STALKER_MESH_INDEX_COUNT] = {
        0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7,
        0, 1, 5, 0, 5, 4, 3, 7, 6, 3, 6, 2,
        0, 4, 7, 0, 7, 3, 1, 2, 6, 1, 6, 5
    };
    memcpy(s_indices, cube_indices, sizeof(cube_indices));
    s_ready = 1;
    return 0;
}

static const float s_cube_vertices[STALKER_MESH_VERTEX_COUNT][3] = {
    {-1.0f,-1.0f,-1.0f}, { 1.0f,-1.0f,-1.0f},
    { 1.0f, 1.0f,-1.0f}, {-1.0f, 1.0f,-1.0f},
    {-1.0f,-1.0f, 1.0f}, { 1.0f,-1.0f, 1.0f},
    { 1.0f, 1.0f, 1.0f}, {-1.0f, 1.0f, 1.0f}
};

static void draw_cube_instance(float angle, float center_x, float center_y,
                               float center_z, float size,
                               const float tint[4])
{
    const float ca = cosf(angle);
    const float sa = sinf(angle);
    const float cb = cosf(angle * 0.55f);
    const float sb = sinf(angle * 0.55f);
    const float aspect = (float)s_width / (float)s_height;
    const float focal = 1.55f;

    for (int i = 0; i < STALKER_MESH_VERTEX_COUNT; ++i) {
        float lx = s_cube_vertices[i][0] * size;
        float ly = s_cube_vertices[i][1] * size;
        float lz = s_cube_vertices[i][2] * size;
        float x = lx * ca - lz * sa + center_x;
        float z = lx * sa + lz * ca + center_z;
        float y = ly * cb - (lz * ca + lx * sa) * sb + center_y;
        float depth = 1.0f / z;
        s_vertices[i * 3] = (x * focal * depth) / aspect;
        s_vertices[i * 3 + 1] = y * focal * depth;
        s_vertices[i * 3 + 2] = 0.25f + (z - 2.2f) * 0.12f;
    }

    rsxBindVertexArrayAttrib(s_context, GCM_VERTEX_ATTRIB_POS, 0,
        s_vertex_offset, sizeof(float) * 3, 3,
        GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
    rsxSetFragmentProgramParameter(s_context, s_fp, s_tint, tint,
        s_fp_offset, GCM_LOCATION_RSX);
    rsxDrawIndexArray(s_context, GCM_TYPE_TRIANGLES, s_index_offset,
        STALKER_MESH_INDEX_COUNT, GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX);
}

void stalker_rsx_scene_draw(f32 angle)
{
    if (!s_ready) return;

    const float scale[4] = {
        (float)s_width * 0.5f, (float)s_height * -0.5f, 0.5f, 0.0f
    };
    const float offset[4] = {
        (float)s_width * 0.5f, (float)s_height * 0.5f, 0.5f, 0.0f
    };
    rsxSetViewport(s_context, 0, 0, (u16)s_width, (u16)s_height,
                   0.0f, 1.0f, scale, offset);
    rsxSetScissor(s_context, 0, 0, (u16)s_width, (u16)s_height);

    /* Clear only depth/stencil; the CPU diagnostic background remains visible. */
    rsxSetClearDepthStencil(s_context, 0xffffff00);
    rsxClearSurface(s_context, GCM_CLEAR_Z | GCM_CLEAR_S);
    rsxSetDepthFunc(s_context, GCM_LESS);
    rsxSetDepthWriteEnable(s_context, GCM_TRUE);
    rsxSetDepthTestEnable(s_context, GCM_TRUE);
    rsxSetShadeModel(s_context, GCM_SHADE_MODEL_SMOOTH);

    rsxLoadVertexProgram(s_context, s_vp, s_vp_code);
    rsxLoadFragmentProgramLocation(s_context, s_fp, s_fp_offset, GCM_LOCATION_RSX);

    /*
     * Three independently transformed cubes share one indexed mesh and RSX
     * buffers. Their different depths exercise the Z-buffer in one frame.
     */
    const float tint_near[4] = {0.20f, 0.82f, 0.48f, 1.0f};
    const float tint_mid[4] = {0.22f, 0.62f, 0.92f, 1.0f};
    const float tint_far[4] = {0.88f, 0.68f, 0.24f, 1.0f};

    draw_cube_instance(angle * 0.72f, -1.55f, 0.0f, 5.0f, 0.82f, tint_near);
    draw_cube_instance(-angle * 0.48f, 0.0f, 0.15f, 6.4f, 0.72f, tint_mid);
    draw_cube_instance(angle * 0.36f, 1.65f, -0.12f, 7.8f, 0.64f, tint_far);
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
