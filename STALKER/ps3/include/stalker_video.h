#ifndef STALKER_VIDEO_H
#define STALKER_VIDEO_H

#include <ppu-types.h>

#ifdef __cplusplus
extern "C" {
#endif

s32 stalker_video_init(void);
void stalker_video_begin_frame(u32 clear_color);
void stalker_video_draw_home(u32 selected);
void stalker_video_draw_scene(f32 player_x, f32 player_z, f32 yaw, f32 pitch);
void stalker_video_draw_menu(const char *title, const char *line1,
                             const char *line2, u32 selected);
void stalker_video_present(void);
void stalker_video_shutdown(void);

#ifdef __cplusplus
}
#endif

#endif
