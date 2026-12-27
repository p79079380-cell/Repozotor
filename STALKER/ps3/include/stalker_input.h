#ifndef STALKER_INPUT_H
#define STALKER_INPUT_H

#include <ppu-types.h>

typedef struct StalkerPadState {
    f32 move_x, move_y, look_x, look_y;
    u32 cross, circle, square, triangle;
    u32 l1, r1, l2, r2, start, select, l3, r3;
    u32 dpad_up, dpad_down, dpad_left, dpad_right, connected;
} StalkerPadState;

s32 stalker_input_init(void);
void stalker_input_poll(StalkerPadState *state);
void stalker_input_set_deadzone(u32 value);
void stalker_input_set_sensitivity(u32 percent);
void stalker_input_rumble(u8 small_motor, u8 large_motor);
void stalker_input_shutdown(void);

#endif
