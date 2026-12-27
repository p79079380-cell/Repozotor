#include "stalker_menu.h"
#include <string.h>

#define BTN_UP      0x0001
#define BTN_DOWN    0x0002
#define BTN_LEFT    0x0004
#define BTN_RIGHT   0x0008
#define BTN_CROSS   0x0010
#define BTN_CIRCLE  0x0020
#define BTN_START   0x0040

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
    return b;
}

void stalker_menu_init(StalkerMenuState *m)
{
    if (!m) return;
    memset(m, 0, sizeof(*m));
    m->deadzone = 18;
    m->sensitivity = 100;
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

    if (pressed & BTN_UP) m->selected = (m->selected + 1) % 2;
    if (pressed & BTN_DOWN) m->selected = (m->selected + 1) % 2;

    if (pressed & BTN_LEFT) {
        if (m->selected == 0 && m->deadzone > 4) m->deadzone -= 2;
        if (m->selected == 1 && m->sensitivity > 50) m->sensitivity -= 5;
        m->changed = 1;
    }
    if (pressed & BTN_RIGHT) {
        if (m->selected == 0 && m->deadzone < 40) m->deadzone += 2;
        if (m->selected == 1 && m->sensitivity < 150) m->sensitivity += 5;
        m->changed = 1;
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
