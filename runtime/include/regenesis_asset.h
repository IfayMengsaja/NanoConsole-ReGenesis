/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef REGENESIS_ASSET_H
#define REGENESIS_ASSET_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct RgAssetReader RgAssetReader;
enum { RG_ASSET_RAW=0, RG_ASSET_RGPK=1 };
/* Private immutable regular file, explicit format. NULL on failure.
 * Maximum 8 live readers per process. Handles are not thread-safe.
 * Close once; never reuse a closed pointer. No implicit fallback on corruption. */
RgAssetReader *rg_asset_open(const char *path, uint32_t mode);
int32_t rg_asset_size(const RgAssetReader *handle, uint64_t *out);
int64_t rg_asset_read_at(RgAssetReader *handle,uint64_t offset,uint8_t *dst,size_t count);
void rg_asset_close(RgAssetReader *handle);
/* Packed directory (manifest + RGPK files), built by `rg-pack pack-dir`. Lookup is ASCII case-insensitive;
 * unsafe paths (.., absolute, backslash) are rejected. Readers returned here are ordinary RgAssetReaders:
 * use rg_asset_size/read_at/close. They count toward the same 8-handle limit. */
typedef struct RgVfs RgVfs;
RgVfs *rg_vfs_open(const char *root);
size_t rg_vfs_count(const RgVfs *vfs);
int32_t rg_vfs_file_size(const RgVfs *vfs, const char *path, uint64_t *out); /* 0 found, -1 otherwise */
RgAssetReader *rg_vfs_open_file(const RgVfs *vfs, const char *path);
void rg_vfs_close(RgVfs *vfs);
#ifdef __cplusplus
}
#endif
#endif
