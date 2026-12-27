#include <malloc.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ppu-types.h>
#include <rsx/rsx.h>
#include <sysutil/video.h>
#include "stalker_video.h"

#define STALKER_HOST_SIZE (128 * 1024 * 1024)
#define STALKER_CB_SIZE   0x80000
#define STALKER_FB_COUNT  2
#define STALKER_LABEL     255

static gcmContextData *s_context = NULL;
static void *s_host = NULL;
static u32 *s_color[STALKER_FB_COUNT];
static u32 s_color_offset[STALKER_FB_COUNT];
static u32 *s_depth = NULL;
static u32 s_depth_offset = 0;
static u32 s_width = 0;
static u32 s_height = 0;
static u32 s_pitch = 0;
static u32 s_current_fb = 0;
static u32 s_first_flip = 1;
static u32 s_label = 1;
static int s_ready = 0;

static void wait_rsx_idle(void)
{
    rsxSetWriteBackendLabel(s_context, STALKER_LABEL, s_label);
    rsxSetWaitLabel(s_context, STALKER_LABEL, s_label);
    rsxFlushBuffer(s_context);
    while (*(volatile u32 *)gcmGetLabelAddress(STALKER_LABEL) != s_label)
        usleep(30);
    ++s_label;
}

static s32 configure_video(void)
{
    videoResolution resolution;
    s32 resolution_id = VIDEO_RESOLUTION_720;
    s32 result = videoGetResolutionAvailability(VIDEO_PRIMARY,
        VIDEO_RESOLUTION_720, VIDEO_ASPECT_AUTO, 0);

    if (result != 1) {
        resolution_id = VIDEO_RESOLUTION_480;
        result = videoGetResolutionAvailability(VIDEO_PRIMARY,
            VIDEO_RESOLUTION_480, VIDEO_ASPECT_AUTO, 0);
    }
    if (result != 1) return -1;
    if (videoGetResolution(resolution_id, &resolution) != 0) return -1;

    videoConfiguration config;
    memset(&config, 0, sizeof(config));
    config.resolution = (u8)resolution_id;
    config.format = VIDEO_BUFFER_FORMAT_XRGB;
    config.aspect = VIDEO_ASPECT_AUTO;
    config.pitch = resolution.width * 4;

    if (videoConfigure(VIDEO_PRIMARY, &config, NULL, 0) != 0) return -1;
    s_width = resolution.width;
    s_height = resolution.height;
    s_pitch = s_width * 4;
    return 0;
}

static void set_render_target(u32 index)
{
    gcmSurface surface;
    memset(&surface, 0, sizeof(surface));
    surface.colorFormat = GCM_SURFACE_X8R8G8B8;
    surface.colorTarget = GCM_SURFACE_TARGET_0;
    surface.colorLocation[0] = GCM_LOCATION_RSX;
    surface.colorOffset[0] = s_color_offset[index];
    surface.colorPitch[0] = s_pitch;
    surface.colorLocation[1] = GCM_LOCATION_RSX;
    surface.colorLocation[2] = GCM_LOCATION_RSX;
    surface.colorLocation[3] = GCM_LOCATION_RSX;
    surface.colorPitch[1] = 64;
    surface.colorPitch[2] = 64;
    surface.colorPitch[3] = 64;
    surface.depthFormat = GCM_SURFACE_ZETA_Z24S8;
    surface.depthLocation = GCM_LOCATION_RSX;
    surface.depthOffset = s_depth_offset;
    surface.depthPitch = s_pitch;
    surface.type = GCM_SURFACE_TYPE_LINEAR;
    surface.antiAlias = GCM_SURFACE_CENTER_1;
    surface.width = s_width;
    surface.height = s_height;
    surface.x = 0;
    surface.y = 0;
    rsxSetSurface(s_context, &surface);
}

s32 stalker_video_init(void)
{
    s_host = memalign(1024 * 1024, STALKER_HOST_SIZE);
    if (!s_host) return -1;

    if (rsxInit(&s_context, STALKER_CB_SIZE, STALKER_HOST_SIZE, s_host) != 0)
        return -2;
    if (configure_video() != 0) return -3;

    wait_rsx_idle();
    gcmSetFlipMode(GCM_FLIP_VSYNC);

    for (u32 i = 0; i < STALKER_FB_COUNT; ++i) {
        s_color[i] = (u32 *)rsxMemalign(64, s_height * s_pitch);
        if (!s_color[i]) return -4;
        if (rsxAddressToOffset(s_color[i], &s_color_offset[i]) != 0)
            return -5;
        gcmSetDisplayBuffer(i, s_color_offset[i], s_pitch, s_width, s_height);
    }

    s_depth = (u32 *)rsxMemalign(64, s_height * s_pitch);
    if (!s_depth) return -6;
    if (rsxAddressToOffset(s_depth, &s_depth_offset) != 0) return -7;

    gcmResetFlipStatus();
    s_current_fb = 0;
    s_first_flip = 1;
    set_render_target(s_current_fb);
    s_ready = 1;
    return 0;
}

void stalker_video_begin_frame(u32 clear_color)
{
    if (!s_ready) return;
    rsxSetColorMask(s_context, GCM_COLOR_MASK_B | GCM_COLOR_MASK_G |
        GCM_COLOR_MASK_R | GCM_COLOR_MASK_A);
    rsxSetClearColor(s_context, clear_color);
    rsxSetClearDepthStencil(s_context, 0xffffff00);
    rsxClearSurface(s_context, GCM_CLEAR_R | GCM_CLEAR_G |
        GCM_CLEAR_B | GCM_CLEAR_A | GCM_CLEAR_Z | GCM_CLEAR_S);
}

void stalker_video_present(void)
{
    if (!s_ready) return;
    if (!s_first_flip) {
        while (gcmGetFlipStatus() != 0) usleep(200);
        gcmResetFlipStatus();
    } else {
        gcmResetFlipStatus();
    }

    gcmSetFlip(s_context, s_current_fb);
    rsxFlushBuffer(s_context);
    gcmSetWaitFlip(s_context);

    s_current_fb ^= 1;
    set_render_target(s_current_fb);
    s_first_flip = 0;
}

void stalker_video_shutdown(void)
{
    if (s_context) {
        rsxFinish(s_context, 1);
        s_context = NULL;
    }
    s_ready = 0;
    if (s_host) free(s_host);
    s_host = NULL;
}
