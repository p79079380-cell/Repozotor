#include <stdio.h>
#include <unistd.h>
#include <sys/process.h>
#include <sysutil/sysutil.h>
#include "stalker_input.h"
#include "stalker_video.h"
#include "stalker_menu.h"

SYS_PROCESS_PARAM(1001, 0x100000);

static volatile int s_exit_requested = 0;

static void stalker_sysutil_callback(u64 status, u64 param, void *userdata)
{
    (void)param;
    (void)userdata;
    if (status == SYSUTIL_EXIT_GAME) {
        s_exit_requested = 1;
    }
}

int main(void)
{
    StalkerPadState pad;
    StalkerMenuState menu;
    u32 previous_buttons = 0;
    char line1[64], line2[64];
    u32 scene_open = 0;
    u32 scene_previous_cross = 0;
    f32 scene_angle = 0.0f;

    stalker_menu_init(&menu);
    if (stalker_video_init() != 0) {
        fprintf(stderr, "STALKER: RSX video initialization failed.\\n");
        return 1;
    }
    if (stalker_input_init() != 0) {
        fprintf(stderr, "STALKER: DualShock 3 initialization failed.\\n");
        stalker_video_shutdown();
        return 2;
    }
    if (sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0, stalker_sysutil_callback, NULL) != SYSUTIL_OK) {
        fprintf(stderr, "STALKER: system callback registration failed.\\n");
        stalker_input_shutdown();
        stalker_video_shutdown();
        return 3;
    }

    while (!s_exit_requested) {
        sysUtilCheckCallback();
        if (s_exit_requested) break;

        stalker_input_poll(&pad);
        u32 menu_was_open = menu.opened;
        stalker_menu_update(&menu, &pad, &previous_buttons);
        if (!menu_was_open && !menu.opened) {
            if (pad.cross && !scene_previous_cross) scene_open = !scene_open;
            if (pad.circle) scene_open = 0;
        }
        scene_previous_cross = pad.cross;
        stalker_menu_save(&menu);
        stalker_input_set_deadzone(menu.deadzone);
        stalker_input_set_sensitivity(menu.sensitivity);

        if (menu.opened) {
            snprintf(line1, sizeof(line1), "STICK DEADZONE: %u", (unsigned)menu.deadzone);
            snprintf(line2, sizeof(line2), "LOOK SENSITIVITY: %u%%", (unsigned)menu.sensitivity);
            stalker_video_draw_menu("STALKER", line1, line2, menu.selected);
        } else if (scene_open) {
            scene_angle += 0.012f;
            stalker_video_draw_scene(scene_angle);
        } else {
            stalker_video_draw_home();
        }
        stalker_video_present();
        usleep(1000);
    }

    sysUtilUnregisterCallback(SYSUTIL_EVENT_SLOT0);
    stalker_input_shutdown();
    stalker_video_shutdown();
    return 0;
}
