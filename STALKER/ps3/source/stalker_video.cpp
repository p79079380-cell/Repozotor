#include <malloc.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include <ppu-types.h>
#include <rsx/rsx.h>
#include <sysutil/video.h>
#include "stalker_video.h"
#include "stalker_rsx_scene.h"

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
static u32 s_width = 0, s_height = 0, s_pitch = 0;
static u32 s_current_fb = 0, s_first_flip = 1, s_label = 1;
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
    if (result != 1 || videoGetResolution(resolution_id, &resolution) != 0)
        return -1;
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
    if (rsxInit(&s_context, STALKER_CB_SIZE, STALKER_HOST_SIZE, s_host) != 0) {
        stalker_video_shutdown();
        return -2;
    }
    if (configure_video() != 0) {
        stalker_video_shutdown();
        return -3;
    }
    wait_rsx_idle();
    gcmSetFlipMode(GCM_FLIP_VSYNC);
    for (u32 i = 0; i < STALKER_FB_COUNT; ++i) {
        s_color[i] = (u32 *)rsxMemalign(64, s_height * s_pitch);
        if (!s_color[i]) {
            stalker_video_shutdown();
            return -4;
        }
        if (rsxAddressToOffset(s_color[i], &s_color_offset[i]) != 0) {
            stalker_video_shutdown();
            return -5;
        }
        if (gcmSetDisplayBuffer(i, s_color_offset[i], s_pitch, s_width, s_height) != 0) {
            stalker_video_shutdown();
            return -6;
        }
        memset(s_color[i], 0, s_height * s_pitch);
    }
    s_depth = (u32 *)rsxMemalign(64, s_height * s_pitch);
    if (!s_depth) {
        stalker_video_shutdown();
        return -7;
    }
    if (rsxAddressToOffset(s_depth, &s_depth_offset) != 0) {
        stalker_video_shutdown();
        return -8;
    }
    gcmResetFlipStatus();
    s_current_fb = 0;
    s_first_flip = 1;
    set_render_target(s_current_fb);
    s_ready = 1;
    /* Keep the CPU diagnostic available if shader setup fails. */
    (void)stalker_rsx_scene_init(s_context, s_width, s_height);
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

/* Tiny built-in 5x7 font: no external assets or proprietary game files. */
static const u8 font[36][7] = {
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
 {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
 {6,8,16,30,17,17,14},{31,1,2,4,8,8,8},
 {14,17,17,14,17,17,14},{14,17,17,15,1,2,12},
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},
 {14,17,16,16,16,17,14},{28,18,17,17,17,18,28},
 {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
 {14,4,4,4,4,4,14},{7,2,2,2,18,18,12},
 {17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},
 {14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
 {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
 {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},
 {17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31}
};

static int glyph_index(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'Z') return 10 + c - 'A';
    if (c >= 'a' && c <= 'z') return 10 + c - 'a';
    return -1;
}

static void rect(u32 *fb, int x, int y, int w, int h, u32 color)
{
    if (x < 0 || y < 0 || x + w > (int)s_width || y + h > (int)s_height) return;
    for (int yy = y; yy < y + h; ++yy)
        for (int xx = x; xx < x + w; ++xx)
            fb[yy * (s_pitch / 4) + xx] = color;
}

static void draw_text(u32 *fb, int x, int y, const char *text, int scale, u32 color)
{
    for (; *text; ++text, x += 6 * scale) {
        int index = glyph_index(*text);
        if (*text == ':') {
            rect(fb, x + 2 * scale, y + scale, scale, scale, color);
            rect(fb, x + 2 * scale, y + 5 * scale, scale, scale, color);
        } else if (*text == '-' ) {
            rect(fb, x + scale, y + 3 * scale, 4 * scale, scale, color);
        } else if (*text == '%') {
            rect(fb, x, y, scale, scale, color);
            rect(fb, x + 4 * scale, y + 6 * scale, scale, scale, color);
            rect(fb, x + 2 * scale, y + 2 * scale, scale, 3 * scale, color);
        } else if (index >= 0) {
            for (int row = 0; row < 7; ++row)
                for (int col = 0; col < 5; ++col)
                    if (font[index][row] & (1 << (4 - col)))
                        rect(fb, x + col * scale, y + row * scale,
                             scale, scale, color);
        }
    }
}

void stalker_video_draw_menu(const char *title, const char *line1,
                             const char *line2, u32 selected)
{
    if (!s_ready) return;
    wait_rsx_idle();
    u32 *fb = s_color[s_current_fb];
    const u32 bg = 0x00101713, panel = 0x00202B24;
    const u32 white = 0x00E7EEE9, muted = 0x0096A69B;
    const u32 green = 0x004BC477, black = 0x00101814;
    for (u32 y = 0; y < s_height; ++y)
        for (u32 x = 0; x < s_width; ++x)
            fb[y * (s_pitch / 4) + x] = bg;
    int scale = s_width >= 1280 ? 3 : 2;
    int panel_w = s_width * 2 / 3, panel_h = s_height * 2 / 3;
    int px = (s_width - panel_w) / 2, py = (s_height - panel_h) / 2;
    rect(fb, px, py, panel_w, panel_h, panel);
    rect(fb, px, py, panel_w, 7 * scale, green);
    draw_text(fb, px + 24, py + 24, title ? title : "STALKER", scale, white);
    draw_text(fb, px + 24, py + 24 + 14 * scale,
              "CONTROLLER SETTINGS", scale, muted);
    int row_y = py + panel_h / 2 - 12 * scale;
    rect(fb, px + 16, row_y - 6, panel_w - 32, 12 * scale + 12,
         selected == 0 ? 0x0032473B : panel);
    rect(fb, px + 16, row_y + 14 * scale, panel_w - 32, 12 * scale + 12,
         selected == 1 ? 0x0032473B : panel);
    draw_text(fb, px + 30, row_y, line1 ? line1 : "STICK DEADZONE", scale,
              selected == 0 ? green : white);
    draw_text(fb, px + 30, row_y + 14 * scale,
              line2 ? line2 : "LOOK SENSITIVITY", scale,
              selected == 1 ? green : white);
    draw_text(fb, px + 24, py + panel_h - 28 * scale,
              "UP DOWN SELECT  LEFT RIGHT CHANGE", scale, muted);
    draw_text(fb, px + 24, py + panel_h - 14 * scale,
              "CROSS CLOSE  SELECT RESET", scale, muted);
    __sync_synchronize();
}


void stalker_video_draw_home(u32 selected)
{
    if (!s_ready) return;
    wait_rsx_idle();
    u32 *fb = s_color[s_current_fb];
    const u32 bg = 0x000B0D0D, card = 0x00202A27;
    const u32 white = 0x00E7EEE9, muted = 0x0096A69B;
    const u32 cyan = 0x0048B8D0, dark = 0x00101713;
    const u32 art[3] = { 0x00504432, 0x003A4650, 0x00434A3D };
    const char *names[3] = { "SHADOW OF", "CLEAR SKY", "CALL OF" };
    const char *subs[3] = { "CHERNOBYL", "", "PRIPYAT" };
    for (u32 y = 0; y < s_height; ++y)
        for (u32 x = 0; x < s_width; ++x)
            fb[y * (s_pitch / 4) + x] = bg;
    int scale = s_width >= 1280 ? 3 : 2;
    int gap = 24 * scale;
    int card_w = (int)s_width / 4;
    int card_h = (int)s_height * 3 / 4;
    int total = card_w * 3 + gap * 2;
    int start_x = ((int)s_width - total) / 2;
    int top = ((int)s_height - card_h) / 2;
    for (u32 i = 0; i < 3; ++i) {
        int x = start_x + (int)i * (card_w + gap);
        rect(fb, x, top, card_w, card_h, card);
        rect(fb, x + 5, top + 5, card_w - 10, card_h - 10, art[i]);
        /* Abstract cover silhouettes until legally supplied cover art is installed. */
        rect(fb, x + card_w / 4, top + card_h / 7,
             card_w / 2, card_h / 3, 0x002A302B);
        rect(fb, x + card_w / 3, top + card_h / 6,
             card_w / 3, card_h / 4, 0x00545B50);
        rect(fb, x + 5, top + card_h - 54 * scale,
             card_w - 10, 49 * scale, dark);
        draw_text(fb, x + 16, top + card_h - 43 * scale,
                  names[i], scale, white);
        if (subs[i][0])
            draw_text(fb, x + 16, top + card_h - 31 * scale,
                      subs[i], scale, white);
        if (i == 1)
            draw_text(fb, x + 16, top + card_h - 31 * scale,
                      "GAME", scale, white);
        if (i == selected) {
            rect(fb, x - 5, top - 5, card_w + 10, 5, cyan);
            rect(fb, x - 5, top + card_h, card_w + 10, 5, cyan);
            rect(fb, x - 5, top, 5, card_h, cyan);
            rect(fb, x + card_w, top, 5, card_h, cyan);
            rect(fb, x + 5, top + card_h - 54 * scale,
                 card_w - 10, 5 * scale, cyan);
            draw_text(fb, x + 16, top + card_h - 16 * scale,
                      "MANAGE FILES", scale, white);
        }
    }
    draw_text(fb, 28, 22, "S T A L K E R", scale * 2, white);
    draw_text(fb, 28, (int)s_height - 28 * scale,
              "LEFT RIGHT SELECT  CROSS OPEN  START SETTINGS",
              scale, muted);
    __sync_synchronize();
}


static void scene_pixel(u32 *fb, int x, int y, u32 color)
{
    if (x >= 0 && y >= 0 && x < (int)s_width && y < (int)s_height)
        fb[y * (s_pitch / 4) + x] = color;
}

static void scene_line(u32 *fb, int x0, int y0, int x1, int y1, u32 color)
{
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int error = dx + dy;
    for (;;) {
        scene_pixel(fb, x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int twice = 2 * error;
        if (twice >= dy) { error += dy; x0 += sx; }
        if (twice <= dx) { error += dx; y0 += sy; }
    }
}

static int project_point(float x, float y, float z, float angle,
                         int *screen_x, int *screen_y)
{
    float rx = x * cosf(angle) - z * sinf(angle);
    float rz = x * sinf(angle) + z * cosf(angle) + 4.5f;
    float ry = y * cosf(angle * 0.55f);
    if (rz < 0.5f) return 0;
    float focal = (float)s_height * 0.82f;
    *screen_x = (int)((float)s_width * 0.5f + rx * focal / rz);
    *screen_y = (int)((float)s_height * 0.53f - ry * focal / rz);
    return 1;
}

void stalker_video_draw_scene(f32 angle)
{
    if (!s_ready) return;
    wait_rsx_idle();
    u32 *fb = s_color[s_current_fb];
    const u32 bg = 0x000B1210;
    const u32 grid = 0x0023342C;
    const u32 cube = 0x0054D68A;
    const u32 accent = 0x00D9E9DF;
    for (u32 y = 0; y < s_height; ++y)
        for (u32 x = 0; x < s_width; ++x)
            fb[y * (s_pitch / 4) + x] = bg;

    /* Perspective ground grid: a lightweight CPU diagnostic, not the final RSX renderer. */
    for (int i = -5; i <= 5; ++i) {
        int ax, ay, bx, by;
        if (project_point((float)i, 1.25f, 0.0f, angle * 0.18f, &ax, &ay) &&
            project_point((float)i, 1.25f, 9.0f, angle * 0.18f, &bx, &by))
            scene_line(fb, ax, ay, bx, by, grid);
        if (project_point(-5.0f, 1.25f, (float)(i + 5) * 0.9f,
                          angle * 0.18f, &ax, &ay) &&
            project_point(5.0f, 1.25f, (float)(i + 5) * 0.9f,
                          angle * 0.18f, &bx, &by))
            scene_line(fb, ax, ay, bx, by, grid);
    }

    const float vertices[8][3] = {
        {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},
        {-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}
    };
    const int edges[12][2] = {
        {0,1},{1,2},{2,3},{3,0},{4,5},{5,6},
        {6,7},{7,4},{0,4},{1,5},{2,6},{3,7}
    };
    int sx[8], sy[8], valid[8];
    for (int i = 0; i < 8; ++i)
        valid[i] = project_point(vertices[i][0], vertices[i][1],
                                 vertices[i][2], angle, &sx[i], &sy[i]);
    for (int i = 0; i < 12; ++i) {
        int a = edges[i][0], b = edges[i][1];
        if (valid[a] && valid[b])
            scene_line(fb, sx[a], sy[a], sx[b], sy[b], cube);
    }

    int cx, cy;
    if (project_point(0.0f, 0.0f, 0.0f, angle, &cx, &cy)) {
        scene_line(fb, cx - 7, cy, cx + 7, cy, accent);
        scene_line(fb, cx, cy - 7, cx, cy + 7, accent);
    }
    int scale = s_width >= 1280 ? 3 : 2;
    draw_text(fb, 24, 20, "CPU 3D DIAGNOSTIC", scale, accent);
    draw_text(fb, 24, 20 + 12 * scale,
              "CROSS CLOSE  CIRCLE HOME", scale, 0x0096A69B);
    stalker_rsx_scene_draw(angle);
    __sync_synchronize();
}

void stalker_video_present(void)
{
    if (!s_ready) return;
    if (!s_first_flip) {
        while (gcmGetFlipStatus() != 0) usleep(200);
        gcmResetFlipStatus();
    } else gcmResetFlipStatus();
    gcmSetFlip(s_context, s_current_fb);
    rsxFlushBuffer(s_context);
    gcmSetWaitFlip(s_context);
    s_current_fb ^= 1;
    set_render_target(s_current_fb);
    s_first_flip = 0;
}

void stalker_video_shutdown(void)
{
    if (s_context) stalker_rsx_scene_shutdown();
    if (s_context) {
        rsxFinish(s_context, 1);
        s_context = NULL;
    }

    /* RSX allocations must be returned even when initialization failed midway. */
    for (u32 i = 0; i < STALKER_FB_COUNT; ++i) {
        if (s_color[i]) {
            rsxFree(s_color[i]);
            s_color[i] = NULL;
        }
        s_color_offset[i] = 0;
    }
    if (s_depth) {
        rsxFree(s_depth);
        s_depth = NULL;
    }
    s_depth_offset = 0;

    s_ready = 0;
    if (s_host) free(s_host);
    s_host = NULL;
    s_width = s_height = s_pitch = 0;
    s_current_fb = 0;
    s_first_flip = 1;
}
