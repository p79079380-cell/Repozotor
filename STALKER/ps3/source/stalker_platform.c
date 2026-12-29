#include <sys/time.h>
#include <unistd.h>
#include <dirent.h>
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
