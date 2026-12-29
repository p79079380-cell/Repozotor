#include <sys/time.h>
#include <unistd.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include "stalker_platform.h"

u64 stalker_platform_time_us(void)
{
    struct timeval now;
    if (gettimeofday(&now, 0) != 0) return 0;
    return ((u64)now.tv_sec * 1000000ULL) + (u64)now.tv_usec;
}

void stalker_platform_sleep_us(u32 microseconds)
{
    usleep((useconds_t)microseconds);
}

int stalker_platform_directory_exists(const char *path)
{
    DIR *dir;
    if (!path || !path[0]) return 0;
    dir = opendir(path);
    if (!dir) return 0;
    closedir(dir);
    return 1;
}


s32 stalker_platform_directory_create(const char *path)
{
    struct stat info;
    if (!path || !path[0]) return -1;
    if (mkdir(path, 0777) == 0) return 0;
    if (errno != EEXIST) return -2;
    if (stat(path, &info) != 0 || !S_ISDIR(info.st_mode)) return -3;
    return 0;
}

s32 stalker_platform_file_size(const char *path, u64 *size)
{
    struct stat info;
    if (!path || !size) return -1;
    if (stat(path, &info) != 0) return -2;
    if (!S_ISREG(info.st_mode)) return -3;
    *size = (u64)info.st_size;
    return 0;
}

s32 stalker_platform_read_file(const char *path, void *buffer,
                               u32 capacity, u32 *bytes_read)
{
    FILE *file;
    size_t count;
    if (bytes_read) *bytes_read = 0;
    if (!path || !buffer || !capacity) return -1;
    file = fopen(path, "rb");
    if (!file) return -2;
    count = fread(buffer, 1, capacity, file);
    if (ferror(file)) { fclose(file); return -3; }
    if (fclose(file) != 0) return -4;
    if (bytes_read) *bytes_read = (u32)count;
    return 0;
}

s32 stalker_platform_write_file(const char *path, const void *buffer,
                                u32 bytes_to_write)
{
    FILE *file;
    if (!path || (!buffer && bytes_to_write)) return -1;
    file = fopen(path, "wb");
    if (!file) return -2;
    if (bytes_to_write &&
        fwrite(buffer, 1, bytes_to_write, file) != bytes_to_write) {
        fclose(file);
        return -3;
    }
    return fclose(file) == 0 ? 0 : -4;
}

s32 stalker_platform_file_open(StalkerPlatformFile *file, const char *path,
                               const char *mode)
{
    FILE *stream;
    if (!file || !path || !mode) return -1;
    file->handle = 0;
    stream = fopen(path, mode);
    if (!stream) return -2;
    file->handle = stream;
    return 0;
}

s32 stalker_platform_file_read(StalkerPlatformFile *file, void *buffer,
                               u32 capacity, u32 *bytes_read)
{
    FILE *stream;
    size_t count;
    if (bytes_read) *bytes_read = 0;
    if (!file || !file->handle || (!buffer && capacity)) return -1;
    stream = (FILE *)file->handle;
    count = capacity ? fread(buffer, 1, capacity, stream) : 0;
    if (ferror(stream)) return -2;
    if (bytes_read) *bytes_read = (u32)count;
    return 0;
}

s32 stalker_platform_file_write(StalkerPlatformFile *file, const void *buffer,
                                u32 bytes_to_write)
{
    FILE *stream;
    if (!file || !file->handle || (!buffer && bytes_to_write)) return -1;
    stream = (FILE *)file->handle;
    if (bytes_to_write &&
        fwrite(buffer, 1, bytes_to_write, stream) != bytes_to_write)
        return -2;
    return 0;
}

s32 stalker_platform_file_seek(StalkerPlatformFile *file, s32 offset,
                               s32 origin)
{
    if (!file || !file->handle) return -1;
    return fseek((FILE *)file->handle, (long)offset, origin) == 0 ? 0 : -2;
}

s32 stalker_platform_file_tell(StalkerPlatformFile *file, u64 *position)
{
    long value;
    if (!file || !file->handle || !position) return -1;
    value = ftell((FILE *)file->handle);
    if (value < 0) return -2;
    *position = (u64)value;
    return 0;
}

s32 stalker_platform_file_close(StalkerPlatformFile *file)
{
    FILE *stream;
    if (!file || !file->handle) return -1;
    stream = (FILE *)file->handle;
    file->handle = 0;
    return fclose(stream) == 0 ? 0 : -2;
}
