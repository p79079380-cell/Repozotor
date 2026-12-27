#include <io/pad.h>
#include <string.h>
#include "stalker_input.h"

#define STICK_DEADZONE 18.0f
#define STICK_CENTER 128.0f

static padData last_pad;
static u32 pad_ready;

static f32 normalize_axis(u32 raw)
{
    f32 value = ((f32)raw - STICK_CENTER) / 127.0f;
    if (value > 1.0f) value = 1.0f;
    if (value < -1.0f) value = -1.0f;
    if (value > -STICK_DEADZONE / 127.0f &&
        value < STICK_DEADZONE / 127.0f)
        return 0.0f;
    return value;
}

s32 stalker_input_init(void)
{
    memset(&last_pad, 0, sizeof(last_pad));
    s32 result = ioPadInit(MAX_PORT_NUM);
    pad_ready = (result == 0 || result == PAD_ERROR_ALREADY_INITIALIZED);
    return pad_ready ? 0 : result;
}

void stalker_input_poll(StalkerPadState *state)
{
    padData current;
    if (!state || !pad_ready) return;

    memset(&current, 0, sizeof(current));
    if (ioPadGetData(0, &current) == 0 && current.len > 0)
        last_pad = current;

    memset(state, 0, sizeof(*state));
    state->connected = last_pad.len > 0;
    state->move_x = normalize_axis(last_pad.ANA_L_H);
    state->move_y = -normalize_axis(last_pad.ANA_L_V);
    state->look_x = normalize_axis(last_pad.ANA_R_H);
    state->look_y = -normalize_axis(last_pad.ANA_R_V);

    state->cross = last_pad.BTN_CROSS;
    state->circle = last_pad.BTN_CIRCLE;
    state->square = last_pad.BTN_SQUARE;
    state->triangle = last_pad.BTN_TRIANGLE;
    state->l1 = last_pad.BTN_L1;
    state->r1 = last_pad.BTN_R1;
    state->l2 = last_pad.BTN_L2;
    state->r2 = last_pad.BTN_R2;
    state->start = last_pad.BTN_START;
    state->select = last_pad.BTN_SELECT;
    state->l3 = last_pad.BTN_L3;
    state->r3 = last_pad.BTN_R3;
    state->dpad_up = last_pad.BTN_UP;
    state->dpad_down = last_pad.BTN_DOWN;
    state->dpad_left = last_pad.BTN_LEFT;
    state->dpad_right = last_pad.BTN_RIGHT;
}

void stalker_input_shutdown(void)
{
    if (pad_ready) ioPadEnd();
    pad_ready = 0;
    memset(&last_pad, 0, sizeof(last_pad));
}
