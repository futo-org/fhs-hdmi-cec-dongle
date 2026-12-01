#ifndef BOOTLOADER_H
#define BOOTLOADER_H

/* Reset into the USB DFU bootloader. Does not return. */
void bootloader_enter(void);

/* Called from Reset_Handler with interrupts masked, before RAM is initialised. */
void early_init(void);

#endif
