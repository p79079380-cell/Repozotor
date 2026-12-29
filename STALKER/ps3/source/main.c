#include <stdio.h>
#include <math.h>
#include <unistd.h>
#include <string.h>
#include <dirent.h>
#include <sys/process.h>
#include <sysutil/sysutil.h>
#include "stalker_input.h"
#include "stalker_video.h"
#include "stalker_menu.h"
#include "stalker_assets.h"
#include "stalker_platform.h"

SYS_PROCESS_PARAM(1001, 0x100000);

static volatile int s_exit_requested = 0;

static void stalker_sysutil_callback(u64 status, u64 param, void *userdata)
{
    (void)param;
    (void)userdata;
    if (status == SYSUTIL_EXIT_GAME) s_exit_requested = 1;
}

int main(void)
{
    StalkerPadState pad;
    StalkerMenuState menu;
    StalkerAssetImportResult import_result;
    u32 previous_buttons = 0, scene_open = 0, scene_previous_cross = 0;
    u32 previous_triangle = 0, import_message_frames = 0;
    u32 previous_left = 0, previous_right = 0, launcher_selected = 0;
    u64 previous_frame_us = 0;
    int import_status = 0;
    char line1[64], line2[64];
    f32 player_x = 0.0f, player_z = 0.0f, player_yaw = 0.0f, player_pitch = 0.0f;
    const char *usb_roots[] = { "/dev_usb000/STALKER", "/dev_usb001/STALKER" };

    stalker_menu_init(&menu);
    memset(&import_result, 0, sizeof(import_result));
    if (stalker_video_init() != 0) {
        fprintf(stderr, "STALKER: RSX video initialization failed.\n");
        return 1;
    }
    if (stalker_input_init() != 0) {
        fprintf(stderr, "STALKER: DualShock 3 initialization failed.\n");
        stalker_video_shutdown();
        return 2;
    }
    if (sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0, stalker_sysutil_callback, NULL) != SYSUTIL_OK) {
        fprintf(stderr, "STALKER: system callback registration failed.\n");
        stalker_input_shutdown();
        stalker_video_shutdown();
        return 3;
    }

    while (!s_exit_requested) {
        u64 frame_now_us = stalker_platform_time_us();
        f32 frame_dt = previous_frame_us && frame_now_us > previous_frame_us
            ? (f32)(frame_now_us - previous_frame_us) / 1000000.0f
            : (1.0f / 60.0f);
        previous_frame_us = frame_now_us;
        if (frame_dt > 0.05f) frame_dt = 0.05f;
        sysUtilCheckCallback();
        if (s_exit_requested) break;
        stalker_input_poll(&pad);
        u32 menu_was_open = menu.opened;
        stalker_menu_update(&menu, &pad, &previous_buttons);

        if (!menu.opened && !scene_open) {
            if (pad.dpad_left && !previous_left && launcher_selected > 0)
                --launcher_selected;
            if (pad.dpad_right && !previous_right && launcher_selected < 2)
                ++launcher_selected;
            if (pad.cross && !scene_previous_cross) {
                if (launcher_selected == 0) scene_open = 1;
                else {
                    import_message_frames = 180;
                    import_status = -2;
                }
            }
            if (pad.triangle && !previous_triangle) {
                import_message_frames = 300;
                import_status = -100;
                for (u32 i = 0; i < 2; ++i) {
                    if (stalker_platform_directory_exists(usb_roots[i])) {
                        import_status = stalker_assets_import(usb_roots[i], &import_result);
                        break;
                    }
                }
            }
        }
        if (!menu_was_open && menu.opened) import_message_frames = 0;
        scene_previous_cross = pad.cross;
        previous_triangle = pad.triangle;
        previous_left = pad.dpad_left;
        previous_right = pad.dpad_right;
        stalker_menu_save(&menu);
        stalker_input_set_deadzone(menu.deadzone);
        stalker_input_set_sensitivity(menu.sensitivity);

        if (menu.opened) {
            snprintf(line1, sizeof(line1), "STICK DEADZONE: %u", (unsigned)menu.deadzone);
            snprintf(line2, sizeof(line2), "LOOK SENSITIVITY: %u%%", (unsigned)menu.sensitivity);
            stalker_video_draw_menu("STALKER", line1, line2, menu.selected);
        } else if (import_message_frames) {
            if (import_status == 0) {
                snprintf(line1, sizeof(line1), "FILES COPIED: %u", (unsigned)import_result.files_copied);
                snprintf(line2, sizeof(line2), "SKIPPED: %u", (unsigned)import_result.files_skipped);
                stalker_video_draw_menu("IMPORT FINISHED", line1, line2, 0);
            } else if (import_status == -2) {
                stalker_video_draw_menu("GAME MODULE PENDING",
                    "THIS TITLE IS NOT PORTED YET",
                    "SELECT SHADOW OF CHERNOBYL", 0);
            } else if (import_status == -100) {
                stalker_video_draw_menu("USB NOT FOUND", "COPY GAME TO USB", "FOLDER: STALKER", 0);
            } else {
                snprintf(line1, sizeof(line1), "FILES COPIED: %u", (unsigned)import_result.files_copied);
                snprintf(line2, sizeof(line2), "SKIPPED: %u", (unsigned)import_result.files_skipped);
                stalker_video_draw_menu("IMPORT FAILED", line1, line2, 0);
            }
            --import_message_frames;
        } else if (scene_open) {
            /* 60 Hz first-person movement: left stick walks, right stick turns. */
            const f32 dt = frame_dt;
            const f32 turn_speed = 2.25f;
            const f32 walk_speed = pad.l1 ? 4.2f : 2.7f;
            player_yaw += pad.look_x * turn_speed * dt;
            player_pitch += pad.look_y * turn_speed * dt;
            if (player_pitch > 1.05f) player_pitch = 1.05f;
            if (player_pitch < -1.05f) player_pitch = -1.05f;
            f32 forward = pad.move_y * walk_speed * dt;
            f32 strafe = pad.move_x * walk_speed * dt;
            f32 next_x = player_x + sinf(player_yaw) * forward +
                         cosf(player_yaw) * strafe;
            f32 next_z = player_z + cosf(player_yaw) * forward -
                         sinf(player_yaw) * strafe;
            int blocked_a = next_x > -6.45f && next_x < -2.75f &&
                            next_z > 9.0f && next_z < 14.0f;
            int blocked_b = next_x > 2.25f && next_x < 6.55f &&
                            next_z > 10.0f && next_z < 16.0f;
            if (!blocked_a && !blocked_b) {
                player_x = next_x;
                player_z = next_z;
            }
            stalker_video_draw_scene(player_x, player_z, player_yaw, player_pitch);
            if (pad.circle) {
                scene_open = 0;
                player_x = player_z = player_yaw = player_pitch = 0.0f;
            }
        } else {
            stalker_video_draw_home(launcher_selected);
        }
        stalker_video_present();
        stalker_platform_sleep_us(1000);
    }

    sysUtilUnregisterCallback(SYSUTIL_EVENT_SLOT0);
    stalker_input_shutdown();
    stalker_video_shutdown();
    return 0;
}
