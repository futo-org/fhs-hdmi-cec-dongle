#ifndef USB_SERIAL_H
#define USB_SERIAL_H

#include <stdint.h>

#define USB_SERIAL_CHARS 24U    /* the 96-bit unique ID in hex */

/* The USB serial number, the same in the application and the bootloader so a
   host can tell it is one device across the switch. Writes USB_SERIAL_CHARS
   UTF-16 characters to out and returns how many. */
uint8_t usb_serial_number(uint16_t *out);

#endif
