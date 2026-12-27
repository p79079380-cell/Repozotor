#ifndef STALKER_RSX_SCENE_H
#define STALKER_RSX_SCENE_H

#include <ppu-types.h>

#ifdef __cplusplus
extern "C" {
#endif

s32 stalker_rsx_scene_init(void);
void stalker_rsx_scene_draw(f32 angle);
void stalker_rsx_scene_shutdown(void);

#ifdef __cplusplus
}
#endif

#endif
