#include <stdio.h>
#include <unistd.h>
#include <sys/process.h>
#include "stalker_input.h"
#include "stalker_video.h"

SYS_PROCESS_PARAM(1001, 0x100000);

int main(void)
{
    StalkerPadState pad;
    u32 clear_color = 0x00101810;
    u32 previous_start = 0;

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

        /* START toggles the clear shade to test the DS3 -> RSX frame path. */
        if (pad.start && !previous_start)
            clear_color = (clear_color == 0x00101810) ? 0x00102030 : 0x00101810;
        previous_start = pad.start;

        stalker_video_begin_frame(clear_color);
        stalker_video_present();
        usleep(1000);
    }

    stalker_input_shutdown();
    stalker_video_shutdown();
    return 0;
}
