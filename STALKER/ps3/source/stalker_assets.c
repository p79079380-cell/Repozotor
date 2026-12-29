#include "stalker_assets.h"
#include "stalker_platform.h"
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>

#define STALKER_ASSET_DEST "/dev_hdd0/game/STK000001/USRDIR/gamedata"
#define STALKER_PATH_CAP 1024
#define STALKER_COPY_CHUNK 32768

static int make_directories(const char *path)
{
    char buffer[STALKER_PATH_CAP];
    size_t length;
    if (!path) return -1;
    length = strlen(path);
    if (length == 0 || length >= sizeof(buffer)) return -1;
    memcpy(buffer, path, length + 1);
    for (size_t i = 1; i < length; ++i) {
        if (buffer[i] == '/') {
            buffer[i] = '\\0';
            if (mkdir(buffer, 0777) != 0 && errno != EEXIST) return -1;
            buffer[i] = '/';
        }
    }
    if (mkdir(buffer, 0777) != 0 && errno != EEXIST) return -1;
    return 0;
}

static int copy_file(const char *source, const char *destination,
                     StalkerAssetImportResult *result)
{
    StalkerPlatformFile in = { 0 }, out = { 0 };
    unsigned char buffer[STALKER_COPY_CHUNK];
    u32 count;
    int status = 0;
    if (stalker_platform_file_open(&in, source, "rb") != 0) return -1;
    if (stalker_platform_file_open(&out, destination, "wb") != 0) {
        stalker_platform_file_close(&in);
        return -2;
    }
    for (;;) {
        if (stalker_platform_file_read(&in, buffer, sizeof(buffer), &count) != 0) {
            status = -3;
            break;
        }
        if (count == 0) break;
        if (stalker_platform_file_write(&out, buffer, count) != 0) {
            status = -4;
            break;
        }
        result->bytes_copied += (u64)count;
    }
    if (stalker_platform_file_close(&in) != 0 && status == 0) status = -5;
    if (stalker_platform_file_close(&out) != 0 && status == 0) status = -6;
    if (status != 0) return status;
    result->files_copied++;
    return 0;
}

static int import_directory(const char *source, const char *destination,
                            StalkerAssetImportResult *result)
{
    DIR *dir = opendir(source);
    struct dirent *entry;
    if (!dir) return -1;
    if (make_directories(destination) != 0) { closedir(dir); return -2; }
    while ((entry = readdir(dir)) != NULL) {
        char src[STALKER_PATH_CAP], dst[STALKER_PATH_CAP];
        struct stat info;
        size_t sl, dl, nl;
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, ".."))
            continue;
        sl = strlen(source); dl = strlen(destination); nl = strlen(entry->d_name);
        if (sl + nl + 2 >= sizeof(src) || dl + nl + 2 >= sizeof(dst)) {
            result->files_skipped++; continue;
        }
        snprintf(src, sizeof(src), "%s/%s", source, entry->d_name);
        snprintf(dst, sizeof(dst), "%s/%s", destination, entry->d_name);
        if (stat(src, &info) != 0) { result->files_skipped++; continue; }
        if (S_ISDIR(info.st_mode)) {
            if (import_directory(src, dst, result) != 0) result->files_skipped++;
        } else if (S_ISREG(info.st_mode)) {
            if (copy_file(src, dst, result) != 0) result->files_skipped++;
        } else result->files_skipped++;
    }
    closedir(dir);
    return 0;
}

s32 stalker_assets_import(const char *source_root,
                          StalkerAssetImportResult *result)
{
    if (!source_root || !result || source_root[0] != '/') return -1;
    memset(result, 0, sizeof(*result));
    return import_directory(source_root, STALKER_ASSET_DEST, result);
}
