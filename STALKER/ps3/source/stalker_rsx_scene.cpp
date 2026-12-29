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
static float *s_ground_vertices = NULL;
static u16 *s_ground_indices = NULL;
static u32 s_vertex_offset = 0;
static u32 s_index_offset = 0;
static u32 s_ground_vertex_offset = 0;
static u32 s_ground_index_offset = 0;
static rsxProgramConst *s_tint = NULL;
static rsxProgramConst *s_projection = NULL;
static rsxProgramConst *s_model_view = NULL;
static int s_ready = 0;

#define STALKER_MESH_VERTEX_COUNT 8
#define STALKER_MESH_INDEX_COUNT 36
#define STALKER_SCENE_OBJECT_COUNT 3
#define STALKER_VERTEX_STRIDE 24

static const float s_cube_vertices[STALKER_MESH_VERTEX_COUNT][3] = {
    {-1.0f,-1.0f,-1.0f}, { 1.0f,-1.0f,-1.0f},
    { 1.0f, 1.0f,-1.0f}, {-1.0f, 1.0f,-1.0f},
    {-1.0f,-1.0f, 1.0f}, { 1.0f,-1.0f, 1.0f},
    { 1.0f, 1.0f, 1.0f}, {-1.0f, 1.0f, 1.0f}
};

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
    s_ground_vertices = (float *)rsxMemalign(128, sizeof(float) * 12);
    s_ground_indices = (u16 *)rsxMemalign(128, sizeof(u16) * 6);
    if (!s_fp_buffer || !s_vertices || !s_indices ||
        !s_ground_vertices || !s_ground_indices) {
        stalker_rsx_scene_shutdown();
        return -2;
    }

    memcpy(s_fp_buffer, s_fp_code, fp_size);
    if (rsxAddressToOffset(s_fp_buffer, &s_fp_offset) != 0 ||
        rsxAddressToOffset(s_vertices, &s_vertex_offset) != 0 ||
        rsxAddressToOffset(s_indices, &s_index_offset) != 0 ||
        rsxAddressToOffset(s_ground_vertices, &s_ground_vertex_offset) != 0 ||
        rsxAddressToOffset(s_ground_indices, &s_ground_index_offset) != 0) {
        stalker_rsx_scene_shutdown();
        return -3;
    }

    s_tint = rsxFragmentProgramGetConst(s_fp, "tint");
    s_projection = rsxVertexProgramGetConst(s_vp, "projMatrix");
    s_model_view = rsxVertexProgramGetConst(s_vp, "modelViewMatrix");
    if (!s_tint || !s_projection || !s_model_view) {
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
    /* Simple local-space terrain slab: two indexed triangles. */
    const float ground[12] = {
        -9.0f, -1.35f, 0.2f,  9.0f, -1.35f, 0.2f,
         9.0f, -1.35f, 24.0f, -9.0f, -1.35f, 24.0f
    };
    const u16 ground_indices[6] = {0, 2, 1, 0, 3, 2};
    memcpy(s_ground_vertices, ground, sizeof(ground));
    memcpy(s_ground_indices, ground_indices, sizeof(ground_indices));
    for (unsigned object = 0; object < STALKER_SCENE_OBJECT_COUNT; ++object) {
        float *slice = s_vertices + object * STALKER_VERTEX_STRIDE;
        for (int vertex = 0; vertex < STALKER_MESH_VERTEX_COUNT; ++vertex) {
            slice[vertex * 3] = s_cube_vertices[vertex][0];
            slice[vertex * 3 + 1] = s_cube_vertices[vertex][1];
            slice[vertex * 3 + 2] = s_cube_vertices[vertex][2];
        }
    }
    s_ready = 1;
    return 0;
}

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

static void mat4_transpose(float out[16], const float in[16])
{
    for (int row = 0; row < 4; ++row)
        for (int col = 0; col < 4; ++col)
            out[row * 4 + col] = in[col * 4 + row];
}

static void draw_cube_instance(unsigned object_index, float angle,
                               float center_x, float center_y, float center_z,
                               float scale_x, float scale_y, float scale_z,
                               const float view_matrix[16],
                               const float tint[4])
{
    float model[16], rotation_y[16], rotation_x[16], translation[16];
    float scaling[16], rotation_scale[16];
    float temp[16], model_view[16], gpu_model_view[16];
    mat4_identity(rotation_y);
    mat4_identity(rotation_x);
    mat4_identity(translation);
    mat4_identity(scaling);
    scaling[0] = scale_x;
    scaling[5] = scale_y;
    scaling[10] = scale_z;
    const float ca = cosf(angle), sa = sinf(angle);
    const float cb = cosf(angle * 0.55f), sb = sinf(angle * 0.55f);
    rotation_y[0] = ca; rotation_y[2] = -sa;
    rotation_y[8] = sa; rotation_y[10] = ca;
    rotation_x[5] = cb; rotation_x[6] = sb;
    rotation_x[9] = -sb; rotation_x[10] = cb;
    translation[12] = center_x;
    translation[13] = center_y;
    translation[14] = center_z;
    mat4_multiply(temp, rotation_x, scaling);
    mat4_multiply(rotation_scale, rotation_y, temp);
    mat4_multiply(model, translation, rotation_scale);
    mat4_multiply(model_view, view_matrix, model);
    mat4_transpose(gpu_model_view, model_view);

    /* Each object keeps a distinct immutable local-space vertex slice. */
    rsxBindVertexArrayAttrib(s_context, GCM_VERTEX_ATTRIB_POS, 0,
        s_vertex_offset + object_index * STALKER_VERTEX_STRIDE * sizeof(float),
        sizeof(float) * 3, 3, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
    rsxSetVertexProgramParameter(s_context, s_vp, s_model_view, gpu_model_view);
    rsxSetFragmentProgramParameter(s_context, s_fp, s_tint, tint,
        s_fp_offset, GCM_LOCATION_RSX);
    rsxLoadFragmentProgramLocation(s_context, s_fp, s_fp_offset, GCM_LOCATION_RSX);
    rsxDrawIndexArray(s_context, GCM_TYPE_TRIANGLES, s_index_offset,
        STALKER_MESH_INDEX_COUNT, GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX);
}

void stalker_rsx_scene_draw(f32 player_x, f32 player_z, f32 yaw, f32 pitch)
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
     * Camera looks down +Z. Projection and per-object model-view matrices are
     * uploaded to the RSX vertex program; vertices remain in local space.
     */
    float view[16], projection[16];
    mat4_identity(view);
    /* First-person camera: inverse yaw rotation followed by inverse position. */
    const float cy = cosf(yaw), sy = sinf(yaw);
    const float cp = cosf(pitch), sp = sinf(pitch);
    /* Camera basis includes vertical look; translation is the inverse camera pose. */
    view[0] = cy;
    view[8] = -sy;
    view[1] = -sy * sp;
    view[5] = cp;
    view[9] = -cy * sp;
    view[2] = sy * cp;
    view[6] = sp;
    view[10] = cy * cp;
    view[12] = -(cy * player_x - sy * player_z);
    view[13] = -((-sy * sp) * player_x + cp * 0.40f +
                 (-cy * sp) * player_z);
    view[14] = -(sy * cp * player_x + sp * 0.40f +
                 cy * cp * player_z);
    const float f = 1.0f / tanf(65.0f * 0.00872664626f);
    const float aspect = (float)s_width / (float)s_height;
    const float near_plane = 0.10f, far_plane = 40.0f;
    memset(projection, 0, sizeof(projection));
    projection[0] = f / aspect;
    projection[5] = f;
    projection[10] = far_plane / (far_plane - near_plane);
    projection[11] = 1.0f;
    projection[14] = -(near_plane * far_plane) / (far_plane - near_plane);
    float gpu_projection[16];
    mat4_transpose(gpu_projection, projection);
    rsxSetVertexProgramParameter(s_context, s_vp, s_projection, gpu_projection);

    /* First walkable Zone blockout: low-poly buildings reuse RSX cube mesh. */
    const float building_a[4] = {0.34f, 0.39f, 0.31f, 1.0f};
    const float building_b[4] = {0.29f, 0.33f, 0.28f, 1.0f};
    draw_cube_instance(0, 0.0f, -4.6f, 0.55f, 11.5f,
                       1.65f, 1.9f, 2.2f, view, building_a);
    draw_cube_instance(0, 0.0f, 4.4f, 0.35f, 13.0f,
                       1.9f, 1.5f, 2.6f, view, building_b);

    /* Ground plane for first-person exploration. */
    float ground_model_view[16], gpu_ground_model_view[16];
    mat4_multiply(ground_model_view, view, (const float[16]){
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    });
    mat4_transpose(gpu_ground_model_view, ground_model_view);
    rsxBindVertexArrayAttrib(s_context, GCM_VERTEX_ATTRIB_POS, 0,
        s_ground_vertex_offset, sizeof(float) * 3, 3,
        GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
    rsxSetVertexProgramParameter(s_context, s_vp, s_model_view, gpu_ground_model_view);
    const float ground_tint[4] = {0.12f, 0.19f, 0.14f, 1.0f};
    rsxSetFragmentProgramParameter(s_context, s_fp, s_tint, ground_tint,
        s_fp_offset, GCM_LOCATION_RSX);
    rsxLoadFragmentProgramLocation(s_context, s_fp, s_fp_offset, GCM_LOCATION_RSX);
    rsxDrawIndexArray(s_context, GCM_TYPE_TRIANGLES, s_ground_index_offset,
        6, GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX);
}

void stalker_rsx_scene_shutdown(void)
{
    if (s_vertices) rsxFree(s_vertices);
    if (s_indices) rsxFree(s_indices);
    if (s_ground_vertices) rsxFree(s_ground_vertices);
    if (s_ground_indices) rsxFree(s_ground_indices);
    if (s_fp_buffer) rsxFree(s_fp_buffer);
    s_vertices = NULL;
    s_indices = NULL;
    s_ground_vertices = NULL;
    s_ground_indices = NULL;
    s_fp_buffer = NULL;
    s_fp_offset = s_vertex_offset = s_index_offset = 0;
    s_ground_vertex_offset = s_ground_index_offset = 0;
    s_tint = NULL;
    s_projection = NULL;
    s_model_view = NULL;
    s_context = NULL;
    s_width = s_height = 0;
    s_ready = 0;
}
