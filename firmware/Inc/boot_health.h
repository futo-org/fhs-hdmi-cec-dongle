#ifndef BOOT_HEALTH_H
#define BOOT_HEALTH_H

/* Tells the bootloader this image works. Once USB has stayed configured for
   a few seconds the image confirms itself in the boot state page. Until
   then it feeds the bootloader's watchdog only for a trial window, so an
   image whose USB never comes up is reset and rolled back. */
void boot_health_init(void);
void boot_health_task(void);

#endif
