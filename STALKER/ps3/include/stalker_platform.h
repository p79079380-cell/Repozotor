#ifndef STALKER_PLATFORM_H
#define STALKER_PLATFORM_H

#include <ppu-types.h>

/* PS3 platform boundary: time, filesystem and basic process services. */
u64 stalker_platform_time_us(void);
void stalker_platform_sleep_us(u32 microseconds);
int stalker_platform_directory_exists(const char *path);
s32 stalker_platform_read_file(const char *path, void *buffer,
                               u32 capacity, u32 *bytes_read);
s32 stalker_platform_write_file(const char *path, const void *buffer,
                                u32 bytes_to_write);

#endif
