#ifndef BOOT_STATE_H
#define BOOT_STATE_H

#include "boot_image.h"

#include <stdbool.h>
#include <stddef.h>

/* The boot state page holds a confirm record for each image that has run
   with USB up. Shared by the application, which writes the records, and the
   bootloader, which reads them and compacts the page. */
bool boot_state_confirmed(uint32_t crc32);

/* An erased record to write, or NULL when the page is full. */
const boot_confirm_t *boot_state_free_record(void);

#endif
