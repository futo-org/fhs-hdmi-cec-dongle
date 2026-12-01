/* FHS CEC dongle USB DFU bootloader. Starts the application under the
   watchdog, rolls back to the backup when a new image fails, and otherwise,
   or when the application asks, stays in DFU mode so the host can write a
   new one. */

#include "app_image.h"
#include "boot.h"
#include "boot_image.h"
#include "boot_state.h"
#include "dfu.h"
#include "rollback.h"
#include "watchdog.h"

#include "stm32f0xx.h"
#include "tusb.h"

#include <stdbool.h>

#define HSI48_HZ             48000000U
#define SYSTICK_HZ           1000U
#define DFU_IDLE_TIMEOUT_MS  30000U
#define BOOT_TRIALS_MAGIC    0xB0071A00UL
#define BOOT_TRIALS_MASK     0x000000FFUL

static volatile uint32_t uptime_ms;

/* The ROM's DFU "leave" jumps here with system memory still mapped at
   address 0, so map our flash back before any interrupt fires. */
void early_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGCOMPEN;
    SYSCFG->CFGR1 &= ~SYSCFG_CFGR1_MEM_MODE;
}

static uint32_t take_reset_flags(void)
{
    uint32_t flags = RCC->CSR;

    RCC->CSR |= RCC_CSR_RMVF;
    return flags;
}

static bool take_dfu_request(void)
{
    bool requested = _boot_request == BOOT_REQUEST_DFU;

    _boot_request = 0;
    return requested;
}

/* RAM survives every reset but power-on, and the ROM bootloader may leave
   anything there, hence the magic. */
static uint32_t trials(uint32_t reset_flags)
{
    if ((reset_flags & RCC_CSR_PORRSTF) != 0U || (_boot_trials & ~BOOT_TRIALS_MASK) != BOOT_TRIALS_MAGIC) {
        return 0;
    }
    return _boot_trials & BOOT_TRIALS_MASK;
}

static void set_trials(uint32_t count)
{
    _boot_trials = BOOT_TRIALS_MAGIC | count;
}

static boot_inputs_t read_inputs(void)
{
    uint32_t reset_flags = take_reset_flags();
    boot_inputs_t in = {
        .dfu_requested = take_dfu_request(),
        .watchdog_reset = (reset_flags & RCC_CSR_IWDGRSTF) != 0U,
        .app_valid = image_valid(IMAGE_SLOT_APP),
        .backup_valid = image_valid(IMAGE_SLOT_BACKUP),
        .state_full = boot_state_free_record() == NULL,
        .trials = trials(reset_flags),
    };
    uint32_t backup_bytes = (uint32_t)((uintptr_t)_backup_end - (uintptr_t)_backup_start);

    if (in.app_valid) {
        in.app_confirmed = boot_state_confirmed(image_crc32(IMAGE_SLOT_APP));
        in.app_fits_backup = image_size(IMAGE_SLOT_APP) <= backup_bytes;
        in.backup_matches_app = in.backup_valid &&
                                image_crc32(IMAGE_SLOT_BACKUP) == image_crc32(IMAGE_SLOT_APP) &&
                                image_size(IMAGE_SLOT_BACKUP) == image_size(IMAGE_SLOT_APP);
    }
    return in;
}

static void start_app(void)
{
    watchdog_start();
    app_image_start();
}

/* SYSCLK and USB from HSI48, trimmed by CRS against the host's start-of-frame. */
static void clock_init(void)
{
    RCC->CR2 |= RCC_CR2_HSI48ON;
    while ((RCC->CR2 & RCC_CR2_HSI48RDY) == 0U) {
    }
    FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY;
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_HSI48;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI48) {
    }
    SystemCoreClock = HSI48_HZ;

    RCC->CFGR3 &= ~RCC_CFGR3_USBSW;
    RCC->APB1ENR |= RCC_APB1ENR_CRSEN | RCC_APB1ENR_USBEN;
    CRS->CR |= CRS_CR_AUTOTRIMEN | CRS_CR_CEN;

    SysTick_Config(HSI48_HZ / SYSTICK_HZ);
}

void SysTick_Handler(void)
{
    uptime_ms++;
}

void USB_IRQHandler(void)
{
    tud_int_handler(0);
}

uint32_t tusb_time_millis_api(void)
{
    return uptime_ms;
}

/* Called by __libc_init_array from the startup code. Linking without the C
   runtime start files keeps exit() and stdio out of the bootloader. */
void _init(void)
{
}

static void run_dfu(bool leave_when_idle)
{
    const tusb_rhport_init_t dev_init = {
        .role = TUSB_ROLE_DEVICE,
        .speed = TUSB_SPEED_FULL,
    };

    clock_init();
    __enable_irq();
    tusb_init(0, &dev_init);

    for (;;) {
        tud_task();
        if (leave_when_idle && dfu_idle_ms() >= DFU_IDLE_TIMEOUT_MS) {
            NVIC_SystemReset();
        }
    }
}

int main(void)
{
    boot_inputs_t in = read_inputs();
    boot_action_t action = boot_decide(&in);

    set_trials(action == BOOT_TRY_APP ? in.trials + 1U : 0U);

    switch (action) {
    case BOOT_START_APP:
    case BOOT_TRY_APP:
        start_app();
        break;
    case BOOT_RESTORE_BACKUP:
        if (rollback_restore()) {
            NVIC_SystemReset();
        }
        run_dfu(false);
        break;
    case BOOT_DFU_UNTIL_IDLE:
        if (boot_should_back_up(&in)) {
            rollback_back_up();
        } else if (boot_should_compact(&in)) {
            rollback_compact_state();
        }
        run_dfu(true);
        break;
    case BOOT_DFU:
        run_dfu(false);
        break;
    }
    for (;;) {
    }
}
