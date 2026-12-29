#ifndef STALKER_PLATFORM_H
#define STALKER_PLATFORM_H

#include <ppu-types.h>

/* Small PS3 platform boundary. Keep game/runtime code off direct POSIX calls. */
u64 stalker_platform_time_us(void);
void stalker_platform_sleep_us(u32 microseconds);
int stalker_platform_directory_exists(const char *path);

#endif
