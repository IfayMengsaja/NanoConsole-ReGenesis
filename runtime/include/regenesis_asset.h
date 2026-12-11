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
#ifdef __cplusplus
}
#endif
#endif
