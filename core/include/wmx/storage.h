/* WOODMATRIX - Atomic A/B NOR Flash persistence with CRC32 + Foreign Magic Guard + SysEx */
#ifndef WMX_STORAGE_H
#define WMX_STORAGE_H

#include "wmx/types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    WMX_STORE_OK = 0,
    WMX_STORE_ERR_IO,
    WMX_STORE_ERR_FOREIGN
} wmx_storage_result_t;

typedef struct {
    bool   (*read)(uint32_t slot, uint32_t offset, void *dst, size_t len);
    bool   (*erase_slot)(uint32_t slot);
    bool   (*write)(uint32_t slot, uint32_t offset, const void *src, size_t len);
    uint32_t slot_count;
} wmx_storage_io_t;

uint32_t             wmx_crc32(const void *data, size_t len);
bool                 wmx_storage_load(const wmx_storage_io_t *io, wmx_save_t *out_save, uint32_t *out_seq_gen);
wmx_storage_result_t wmx_storage_save(const wmx_storage_io_t *io, const wmx_save_t *save, bool force_overwrite_foreign);

#endif
