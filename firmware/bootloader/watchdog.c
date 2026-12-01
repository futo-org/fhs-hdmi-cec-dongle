#include "watchdog.h"
#include "boot_watchdog.h"

#include "stm32f0xx.h"

void watchdog_start(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_DBGMCUEN;
    DBGMCU->APB1FZ |= DBGMCU_APB1_FZ_DBG_IWDG_STOP;

    IWDG->KR = IWDG_KEY_START;
    IWDG->KR = IWDG_KEY_ACCESS;
    IWDG->PR = IWDG_PRESCALER_128;
    IWDG->RLR = IWDG_RLR_RL;
    while (IWDG->SR != 0U) {
    }
    IWDG->KR = IWDG_KEY_RELOAD;
}
