#ifndef STALKER_ASSETS_H
#define STALKER_ASSETS_H

#include <ppu-types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct StalkerAssetImportResult {
    u32 files_copied;
    u64 bytes_copied;
    u32 files_skipped;
} StalkerAssetImportResult;

/* Copies a legally obtained game installation from USB to the HDD.
 * Existing files are replaced. .db archives are copied unchanged. */
s32 stalker_assets_import(const char *source_root,
                          StalkerAssetImportResult *result);

#ifdef __cplusplus
}
#endif

#endif
