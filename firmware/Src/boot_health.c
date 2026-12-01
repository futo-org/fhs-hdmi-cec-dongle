#include "boot_health.h"
#include "boot_state.h"
#include "boot_watchdog.h"
#include "main.h"

#include "tusb.h"

#include <stdbool.h>

#define CONFIRM_AFTER_MOUNTED_MS 5000U
#define TRIAL_WINDOW_MS          60000U

static bool confirmed;
static bool confirm_tried;
static bool mounted;
static uint32_t mounted_at;

static uint32_t own_crc32(void)
{
    return _app_header.crc32;
}

static bool erase_state_page(void)
{
    FLASH_EraseInitTypeDef erase = {
        .TypeErase = FLASH_TYPEERASE_PAGES,
        .PageAddress = (uint32_t)_boot_state_page,
        .NbPages = 1,
    };
    uint32_t bad_page;

    return HAL_FLASHEx_Erase(&erase, &bad_page) == HAL_OK;
}

/* A full or garbled page loses the backup's record too; a restored backup
   then runs as a trial and confirms itself again. */
static void confirm(void)
{
    const boot_confirm_t *record = boot_state_free_record();

    HAL_FLASH_Unlock();
    if (record == NULL && erase_state_page()) {
        record = &_boot_state_page[0];
    }
    if (record != NULL &&
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, (uint32_t)&record->crc32, own_crc32()) == HAL_OK) {
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, (uint32_t)&record->magic, BOOT_CONFIRM_MAGIC);
    }
    HAL_FLASH_Lock();
    confirmed = boot_state_confirmed(own_crc32());
}

static void track_usb(uint32_t now)
{
    if (!tud_mounted()) {
        mounted = false;
        return;
    }
    if (!mounted) {
        mounted = true;
        mounted_at = now;
    }
    if (!confirmed && !confirm_tried && now - mounted_at >= CONFIRM_AFTER_MOUNTED_MS) {
        confirm_tried = true;
        confirm();
    }
}

void boot_health_init(void)
{
    confirmed = boot_state_confirmed(own_crc32());
}

void boot_health_task(void)
{
    uint32_t now = HAL_GetTick();

    track_usb(now);
    if (confirmed || now < TRIAL_WINDOW_MS) {
        IWDG->KR = IWDG_KEY_RELOAD;
    }
}
