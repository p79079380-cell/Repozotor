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
#define STALKER_SCENE_OBJECT_COUNT 3
#define STALKER_VERTEX_STRIDE 24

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
        sizeof(float) * STALKER_VERTEX_STRIDE * STALKER_SCENE_OBJECT_COUNT);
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

/* Column-major matrix helpers keep object, view and projection transforms explicit. */
static void mat4_identity(float m[16])
{
    memset(m, 0, sizeof(float) * 16);
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}

static void mat4_multiply(float out[16], const float a[16], const float b[16])
{
    float result[16];
    for (int col = 0; col < 4; ++col)
        for (int row = 0; row < 4; ++row) {
            result[col * 4 + row] = 0.0f;
            for (int k = 0; k < 4; ++k)
                result[col * 4 + row] += a[k * 4 + row] * b[col * 4 + k];
        }
    memcpy(out, result, sizeof(result));
}

static void mat4_transform(const float m[16], float x, float y, float z,
                           float out[4])
{
    out[0] = m[0]*x + m[4]*y + m[8]*z + m[12];
    out[1] = m[1]*x + m[5]*y + m[9]*z + m[13];
    out[2] = m[2]*x + m[6]*y + m[10]*z + m[14];
    out[3] = m[3]*x + m[7]*y + m[11]*z + m[15];
}

static void draw_cube_instance(unsigned object_index, float angle,
                               float center_x, float center_y, float center_z,
                               float size, const float view_projection[16],
                               const float tint[4])
{
    float model[16], rotation_y[16], rotation_x[16], translation[16];
    float temp[16], model_view_projection[16];
    mat4_identity(rotation_y);
    mat4_identity(rotation_x);
    mat4_identity(translation);
    const float ca = cosf(angle), sa = sinf(angle);
    const float cb = cosf(angle * 0.55f), sb = sinf(angle * 0.55f);
    rotation_y[0] = ca; rotation_y[2] = -sa;
    rotation_y[8] = sa; rotation_y[10] = ca;
    rotation_x[5] = cb; rotation_x[6] = sb;
    rotation_x[9] = -sb; rotation_x[10] = cb;
    translation[12] = center_x;
    translation[13] = center_y;
    translation[14] = center_z;
    mat4_multiply(temp, rotation_y, rotation_x);
    mat4_multiply(model, translation, temp);
    mat4_multiply(model_view_projection, view_projection, model);

    /* Build into temporary CPU memory first. If the object crosses behind
       the camera plane, skip the whole draw rather than leaving stale vertices
       in its RSX slice from the previous frame. Full triangle clipping is a
       later renderer task; this conservative reject is safe for this test mesh. */
    float transformed[STALKER_VERTEX_STRIDE];
    for (int i = 0; i < STALKER_MESH_VERTEX_COUNT; ++i) {
        float clip[4];
        mat4_transform(model_view_projection,
            s_cube_vertices[i][0] * size,
            s_cube_vertices[i][1] * size,
            s_cube_vertices[i][2] * size, clip);
        if (clip[3] <= 0.001f) return;
        const float inv_w = 1.0f / clip[3];
        transformed[i * 3] = clip[0] * inv_w;
        transformed[i * 3 + 1] = clip[1] * inv_w;
        transformed[i * 3 + 2] = clip[2] * inv_w;
    }

    float *object_vertices = s_vertices + object_index * STALKER_VERTEX_STRIDE;
    memcpy(object_vertices, transformed, sizeof(transformed));

    /* Each object owns a distinct RSX vertex slice: no CPU overwrite race
       while earlier draw commands are still being consumed by the GPU. */
    rsxBindVertexArrayAttrib(s_context, GCM_VERTEX_ATTRIB_POS, 0,
        s_vertex_offset + object_index * STALKER_VERTEX_STRIDE * sizeof(float),
        sizeof(float) * 3, 3, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
    rsxSetFragmentProgramParameter(s_context, s_fp, s_tint, tint,
        s_fp_offset, GCM_LOCATION_RSX);
    rsxLoadFragmentProgramLocation(s_context, s_fp, s_fp_offset, GCM_LOCATION_RSX);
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

    /*
     * Camera looks down +Z. Model, view and perspective matrices are composed
     * on the PPU for now; RSX receives clip-space vertices and rasterizes them.
     */
    float view[16], projection[16], view_projection[16];
    mat4_identity(view);
    const float f = 1.0f / tanf(65.0f * 0.00872664626f);
    const float aspect = (float)s_width / (float)s_height;
    const float near_plane = 0.10f, far_plane = 40.0f;
    memset(projection, 0, sizeof(projection));
    projection[0] = f / aspect;
    projection[5] = f;
    projection[10] = far_plane / (far_plane - near_plane);
    projection[11] = 1.0f;
    projection[14] = -(near_plane * far_plane) / (far_plane - near_plane);
    mat4_multiply(view_projection, projection, view);

    const float tint_near[4] = {0.20f, 0.82f, 0.48f, 1.0f};
    const float tint_mid[4] = {0.22f, 0.62f, 0.92f, 1.0f};
    const float tint_far[4] = {0.88f, 0.68f, 0.24f, 1.0f};
    draw_cube_instance(0, angle * 0.72f, -1.55f, 0.0f, 5.0f,
                       0.82f, view_projection, tint_near);
    draw_cube_instance(1, -angle * 0.48f, 0.0f, 0.15f, 6.4f,
                       0.72f, view_projection, tint_mid);
    draw_cube_instance(2, angle * 0.36f, 1.65f, -0.12f, 7.8f,
                       0.64f, view_projection, tint_far);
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
