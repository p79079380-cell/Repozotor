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
    config[bytes] = '\0';
    if (sscanf(config, "%u %u", &deadzone, &sensitivity) == 2) {
        if (deadzone >= 4 && deadzone <= 40) m->deadzone = deadzone;
        if (sensitivity >= 50 && sensitivity <= 150) m->sensitivity = sensitivity;
    }
}

void stalker_menu_init(StalkerMenuState *m)
{
    if (!m) return;
    memset(m, 0, sizeof(*m));
    m->deadzone = 18;
    m->sensitivity = 100;
    load_settings(m);
}

void stalker_menu_save(StalkerMenuState *m)
{
    char config[64];
    int length;
    if (!m || !m->changed) return;
    length = snprintf(config, sizeof(config), "%u %u\n",
                      (unsigned)m->deadzone, (unsigned)m->sensitivity);
    if (length > 0 && (u32)length < sizeof(config) &&
        stalker_platform_write_file(CONFIG_PATH, config, (u32)length) == 0)
        m->changed = 0;
}

void stalker_menu_update(StalkerMenuState *m, const StalkerPadState *p,
                         u32 *previous_buttons)
{
    if (!m || !p || !previous_buttons) return;
    u32 now = current_buttons(p);
    u32 pressed = now & ~(*previous_buttons);
    *previous_buttons = now;

    if (pressed & BTN_START) m->opened = !m->opened;
    if (!m->opened) return;
    if (pressed & BTN_CIRCLE) { m->opened = 0; return; }
    if (pressed & BTN_SELECT) {
        m->deadzone = 18;
        m->sensitivity = 100;
        m->changed = 1;
    }
    if (pressed & (BTN_UP | BTN_DOWN)) m->selected ^= 1;
    if (pressed & BTN_LEFT) {
        if (m->selected == 0 && m->deadzone > 4) {
            m->deadzone -= 2;
            m->changed = 1;
        }
        if (m->selected == 1 && m->sensitivity > 50) {
            m->sensitivity -= 5;
            m->changed = 1;
        }
    }
    if (pressed & BTN_RIGHT) {
        if (m->selected == 0 && m->deadzone < 40) {
            m->deadzone += 2;
            m->changed = 1;
        }
        if (m->selected == 1 && m->sensitivity < 150) {
            m->sensitivity += 5;
            m->changed = 1;
        }
    }
    if (pressed & BTN_CROSS) m->opened = 0;
}

const char *stalker_menu_item_name(u32 index)
{
    static const char *names[] = { "Stick deadzone", "Look sensitivity" };
    return index < 2 ? names[index] : "";
}

u32 stalker_menu_item_value(const StalkerMenuState *m, u32 index)
{
    if (!m) return 0;
    if (index == 0) return m->deadzone;
    if (index == 1) return m->sensitivity;
    return 0;
}
