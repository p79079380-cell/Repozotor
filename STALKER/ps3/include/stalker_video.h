#ifndef STALKER_VIDEO_H
#define STALKER_VIDEO_H

#include <ppu-types.h>

#ifdef __cplusplus
extern "C" {
#endif

s32 stalker_video_init(void);
void stalker_video_begin_frame(u32 clear_color);
void stalker_video_present(void);
void stalker_video_shutdown(void);

#ifdef __cplusplus
}
#endif

#endif
