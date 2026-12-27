#include <stdio.h>
#include <unistd.h>
#include <sys/process.h>
#include "stalker_input.h"
#include "stalker_video.h"
#include "stalker_menu.h"

SYS_PROCESS_PARAM(1001, 0x100000);

int main(void)
{
    StalkerPadState pad;
    StalkerMenuState menu;
    u32 previous_buttons = 0;
    char line1[64], line2[64];

    stalker_menu_init(&menu);
    if (stalker_video_init() != 0) {
        fprintf(stderr, "STALKER: RSX video initialization failed.\n");
        return 1;
    }
    if (stalker_input_init() != 0) {
        fprintf(stderr, "STALKER: DualShock 3 initialization failed.\n");
        stalker_video_shutdown();
        return 2;
    }

    for (;;) {
        stalker_input_poll(&pad);
        stalker_menu_update(&menu, &pad, &previous_buttons);
        stalker_menu_save(&menu);
        stalker_input_set_deadzone(menu.deadzone);
        stalker_input_set_sensitivity(menu.sensitivity);

        if (menu.opened) {
            snprintf(line1, sizeof(line1), "STICK DEADZONE: %u", (unsigned)menu.deadzone);
            snprintf(line2, sizeof(line2), "LOOK SENSITIVITY: %u%%", (unsigned)menu.sensitivity);
            stalker_video_draw_menu("STALKER", line1, line2, menu.selected);
        } else {
            stalker_video_begin_frame(0x00101810);
        }
        stalker_video_present();
        usleep(1000);
    }

    stalker_input_shutdown();
    stalker_video_shutdown();
    return 0;
}
