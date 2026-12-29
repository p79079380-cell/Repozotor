#include "stalker_menu.h"
#include <stdio.h>
#include <string.h>
#include "stalker_platform.h"

#define CONFIG_PATH "/dev_hdd0/tmp/stalker_ps3_settings.cfg"
#define BTN_UP      0x0001
#define BTN_DOWN    0x0002
#define BTN_LEFT    0x0004
#define BTN_RIGHT   0x0008
#define BTN_CROSS   0x0010
#define BTN_CIRCLE  0x0020
#define BTN_START   0x0040
#define BTN_SELECT  0x0080

static u32 current_buttons(const StalkerPadState *p)
{
    u32 b = 0;
    if (p->dpad_up) b |= BTN_UP;
    if (p->dpad_down) b |= BTN_DOWN;
    if (p->dpad_left) b |= BTN_LEFT;
    if (p->dpad_right) b |= BTN_RIGHT;
    if (p->cross) b |= BTN_CROSS;
    if (p->circle) b |= BTN_CIRCLE;
    if (p->start) b |= BTN_START;
    if (p->select) b |= BTN_SELECT;
    return b;
}

static void load_settings(StalkerMenuState *m)
{
    char config[64];
    u32 bytes = 0;
    unsigned int deadzone = 18, sensitivity = 100;
    if (stalker_platform_read_file(CONFIG_PATH, config,
                                   sizeof(config) - 1, &bytes) != 0)
        return;
    config[bytes] = '\\0';
    if (sscanf(config, "%u %u", &deadzone, &sensitivity) == 2) {
        if (deadzone >= 4 && deadzone <= 40) m->deadzone = deadzone;
        if (sensitivity >= 50 && sensitivity <= 150) m->sensitivity = sensitivity;
    }
}
void stalker_menu_save(StalkerMenuState *m)
{
    char config[64];
    int length;
    if (!m || !m->changed) return;
    length = snprintf(config, sizeof(config), "%u %u\\n",
                      (unsigned)m->deadzone, (unsigned)m->sensitivity);
    if (length > 0 && (u32)length < sizeof(config) &&
        stalker_platform_write_file(CONFIG_PATH, config, (u32)length) == 0)
        m->changed = 0;
}

