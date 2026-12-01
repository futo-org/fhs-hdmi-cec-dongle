#include "rollback.h"
#include "app_image.h"
#include "boot_image.h"
#include "flash.h"

#include <stdint.h>

static bool copy(const uint32_t *dst, const uint32_t *src, uint32_t size)
{
    for (uint32_t offset = 0; offset < size; offset += FLASH_PAGE_BYTES) {
        uint32_t left = size - offset;
        uint16_t len = (uint16_t)(left < FLASH_PAGE_BYTES ? left : FLASH_PAGE_BYTES);

        if (flash_write_page((uint32_t)(uintptr_t)dst + offset,
                             (const uint8_t *)src + offset, len) != FLASH_OK) {
            return false;
        }
    }
    return true;
}

bool rollback_compact_state(void)
{
    const boot_confirm_t record = {
        .crc32 = image_crc32(IMAGE_SLOT_APP),
        .magic = BOOT_CONFIRM_MAGIC,
    };

    return flash_write_page((uint32_t)(uintptr_t)_boot_state_page, (const uint8_t *)&record,
                            sizeof(record)) == FLASH_OK;
}

bool rollback_back_up(void)
{
    return copy(_backup_start, _app_start, image_size(IMAGE_SLOT_APP)) && rollback_compact_state();
}

bool rollback_restore(void)
{
    return copy(_app_start, _backup_start, image_size(IMAGE_SLOT_BACKUP));
}
