#ifndef STALKER_INPUT_H
#define STALKER_INPUT_H

#include <ppu-types.h>

typedef struct StalkerPadState {
    f32 move_x;
    f32 move_y;
    f32 look_x;
    f32 look_y;
    u32 cross;
    u32 circle;
    u32 square;
    u32 triangle;
    u32 l1;
    u32 r1;
    u32 l2;
    u32 r2;
    u32 start;
    u32 select;
    u32 l3;
    u32 r3;
    u32 dpad_up;
    u32 dpad_down;
    u32 dpad_left;
    u32 dpad_right;
    u32 connected;
} StalkerPadState;

s32 stalker_input_init(void);
void stalker_input_poll(StalkerPadState *state);
void stalker_input_shutdown(void);

#endif
