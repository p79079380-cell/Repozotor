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
    u32 clear_color;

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
        stalker_input_set_deadzone(menu.deadzone);
        stalker_input_set_sensitivity(menu.sensitivity);

        /* Temporary visual state marker; text overlay is a separate task. */
        clear_color = 0x00101810;
        if (menu.opened)
            clear_color = menu.selected == 0 ? 0x00102A18 : 0x00182A10;
        stalker_video_begin_frame(clear_color);
        stalker_video_present();
        usleep(1000);
    }

    stalker_input_shutdown();
    stalker_video_shutdown();
    return 0;
}
