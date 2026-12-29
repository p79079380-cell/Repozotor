#ifndef STALKER_PLATFORM_H
#define STALKER_PLATFORM_H

#include <ppu-types.h>

/* PS3 platform boundary: time, filesystem and basic process services. */
u64 stalker_platform_time_us(void);
void stalker_platform_sleep_us(u32 microseconds);
int stalker_platform_directory_exists(const char *path);
s32 stalker_platform_directory_create(const char *path);
s32 stalker_platform_file_size(const char *path, u64 *size);
s32 stalker_platform_read_file(const char *path, void *buffer,
                               u32 capacity, u32 *bytes_read);
s32 stalker_platform_write_file(const char *path, const void *buffer,
                                u32 bytes_to_write);

/* Streaming file API used for large game archives and resource files. */
typedef struct { void *handle; } StalkerPlatformFile;
s32 stalker_platform_file_open(StalkerPlatformFile *file, const char *path,
                               const char *mode);
s32 stalker_platform_file_read(StalkerPlatformFile *file, void *buffer,
                               u32 capacity, u32 *bytes_read);
s32 stalker_platform_file_write(StalkerPlatformFile *file, const void *buffer,
                                u32 bytes_to_write);
s32 stalker_platform_file_seek(StalkerPlatformFile *file, s32 offset,
                               s32 origin);
s32 stalker_platform_file_tell(StalkerPlatformFile *file, u64 *position);
s32 stalker_platform_file_close(StalkerPlatformFile *file);

#endif
