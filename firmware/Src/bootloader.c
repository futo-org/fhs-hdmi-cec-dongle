#include "bootloader.h"
#include "boot_image.h"
#include "main.h"

const app_image_header_t app_image_header __attribute__((section(".app_header"), used)) = {
    .magic = APP_IMAGE_MAGIC,
};

void bootloader_enter(void)
{
    _boot_request = BOOT_REQUEST_DFU;
    NVIC_SystemReset();
}

/* The Cortex-M0 has no vector table offset register, so the application's
   vectors are copied to the start of RAM and RAM is mapped at address 0. */
void early_init(void)
{
    uint32_t words = (uint32_t)_ram_vectors_size / sizeof(uint32_t);

    for (uint32_t i = 0; i < words; i++) {
        _ram_vectors[i] = _app_start[i];
    }
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    __HAL_SYSCFG_REMAPMEMORY_SRAM();
}
