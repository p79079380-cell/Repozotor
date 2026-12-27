#ifndef STALKER_MENU_H
#define STALKER_MENU_H

#include <ppu-types.h>
#include "stalker_input.h"

typedef struct StalkerMenuState {
    u32 opened;
    u32 selected;
    u32 deadzone;
    u32 sensitivity;
    u32 changed;
} StalkerMenuState;

void stalker_menu_init(StalkerMenuState *menu);
void stalker_menu_update(StalkerMenuState *menu, const StalkerPadState *pad,
                         u32 *previous_buttons);
void stalker_menu_save(StalkerMenuState *menu);
const char *stalker_menu_item_name(u32 index);
u32 stalker_menu_item_value(const StalkerMenuState *menu, u32 index);

#endif
