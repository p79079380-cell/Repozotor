#include <unistd.h>
#include <stdio.h>
#include "stalker_input.h"

/*
 * Early platform bring-up only:
 * - initializes DualShock 3 input
 * - polls and normalizes both analog sticks
 * - keeps a stable input snapshot between hardware change events
 *
 * RSX rendering and game integration are added in later stages.
 */
int main(void)
{
    StalkerPadState pad;

    if (stalker_input_init() != 0) {
        fprintf(stderr, "STALKER: DualShock 3 initialization failed.\n");
        return 1;
    }

    fprintf(stdout, "STALKER PS3 prototype: controller input active.\n");

    for (;;) {
        stalker_input_poll(&pad);
        /* 60 Hz input polling target; not a measured game frame rate. */
        usleep(16666);
    }

    stalker_input_shutdown();
    return 0;
}
