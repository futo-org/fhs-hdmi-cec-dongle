#ifndef BOOT_WATCHDOG_H
#define BOOT_WATCHDOG_H

#define IWDG_KEY_START     0xCCCCU
#define IWDG_KEY_ACCESS    0x5555U
#define IWDG_KEY_RELOAD    0xAAAAU
#define IWDG_PRESCALER_128 (IWDG_PR_PR_2 | IWDG_PR_PR_0)    /* 40 kHz LSI / 128 x 4095 = about 13 s */

#endif
