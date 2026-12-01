#include "boot_state.h"

static size_t record_count(void)
{
    return (size_t)_boot_state_page_size / sizeof(boot_confirm_t);
}

bool boot_state_confirmed(uint32_t crc32)
{
    for (size_t i = 0; i < record_count(); i++) {
        if (_boot_state_page[i].magic == BOOT_CONFIRM_MAGIC && _boot_state_page[i].crc32 == crc32) {
            return true;
        }
    }
    return false;
}

const boot_confirm_t *boot_state_free_record(void)
{
    for (size_t i = 0; i < record_count(); i++) {
        if (_boot_state_page[i].magic == BOOT_ERASED_WORD && _boot_state_page[i].crc32 == BOOT_ERASED_WORD) {
            return &_boot_state_page[i];
        }
    }
    return NULL;
}
