#ifndef STALKER_RSX_SCENE_H
#define STALKER_RSX_SCENE_H

#include <ppu-types.h>
#include <rsx/rsx.h>

#ifdef __cplusplus
extern "C" {
#endif

s32 stalker_rsx_scene_init(gcmContextData *context, u32 width, u32 height);
void stalker_rsx_scene_draw(f32 player_x, f32 player_z, f32 yaw, f32 pitch);
void stalker_rsx_scene_shutdown(void);

#ifdef __cplusplus
}
#endif

#endif
