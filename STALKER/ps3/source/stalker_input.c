#include <io/pad.h>
#include <string.h>
#include <math.h>
#include "stalker_input.h"

#define STICK_CENTER 128.0f
#define STICK_MAX_RADIUS 1.41421356f

static padData last_pad;
static u32 pad_ready;
static f32 stick_deadzone = 18.0f;
static f32 look_sensitivity = 1.0f;

/* Apply a circular deadzone to the stick pair, then restore the full range.
 * This avoids the square deadzone that makes diagonal movement too fast. */
static void normalize_stick(u32 raw_x, u32 raw_y,
                            f32 *out_x, f32 *out_y)
{
    f32 x = ((f32)raw_x - STICK_CENTER) / 127.0f;
    f32 y = ((f32)raw_y - STICK_CENTER) / 127.0f;
    f32 magnitude;
    f32 deadzone = stick_deadzone / 127.0f;
    f32 scaled;

    if (x > 1.0f) x = 1.0f;
    if (x < -1.0f) x = -1.0f;
    if (y > 1.0f) y = 1.0f;
    if (y < -1.0f) y = -1.0f;

    magnitude = sqrtf(x * x + y * y);
    if (magnitude <= deadzone || magnitude < 0.0001f) {
        *out_x = 0.0f;
        *out_y = 0.0f;
        return;
    }

    if (magnitude > 1.0f) magnitude = 1.0f;
    scaled = (magnitude - deadzone) / (1.0f - deadzone);
    if (scaled > 1.0f) scaled = 1.0f;

    /* Mild response curve: finer aiming near center, full speed at edge. */
    scaled = scaled * (0.72f + 0.28f * scaled);
    *out_x = (x / magnitude) * scaled;
    *out_y = (y / magnitude) * scaled;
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
    padInfo2 info;
    padData current;
    f32 move_x, move_y, look_x, look_y;
    u32 connected = 0;

    if (!state) return;
    memset(state, 0, sizeof(*state));
    if (!pad_ready) return;

    memset(&info, 0, sizeof(info));
    if (ioPadGetInfo2(&info) == 0 && (info.port_status[0] & 1))
        connected = 1;

    if (!connected) {
        memset(&last_pad, 0, sizeof(last_pad));
        return;
    }

    memset(&current, 0, sizeof(current));
    if (ioPadGetData(0, &current) != 0 || current.len == 0) {
        /* Never reuse a stale frame if the controller read fails. */
        memset(&last_pad, 0, sizeof(last_pad));
        return;
    }
    last_pad = current;
    state->connected = 1;

    normalize_stick(last_pad.ANA_L_H, last_pad.ANA_L_V, &move_x, &move_y);
    normalize_stick(last_pad.ANA_R_H, last_pad.ANA_R_V, &look_x, &look_y);
    state->move_x = move_x;
    state->move_y = -move_y;
    state->look_x = look_x * look_sensitivity;
    state->look_y = -look_y * look_sensitivity;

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

void stalker_input_set_deadzone(u32 value)
{
    if (value < 4) value = 4;
    if (value > 40) value = 40;
    stick_deadzone = (f32)value;
}

void stalker_input_set_sensitivity(u32 percent)
{
    if (percent < 50) percent = 50;
    if (percent > 150) percent = 150;
    look_sensitivity = (f32)percent / 100.0f;
}

void stalker_input_rumble(u8 small_motor, u8 large_motor)
{
    padActParam motors;
    if (!pad_ready) return;
    memset(&motors, 0, sizeof(motors));
    motors.small_motor = small_motor ? 1 : 0;
    motors.large_motor = large_motor;
    ioPadSetActDirect(0, &motors);
}

void stalker_input_shutdown(void)
{
    if (pad_ready) ioPadEnd();
    pad_ready = 0;
    memset(&last_pad, 0, sizeof(last_pad));
}
