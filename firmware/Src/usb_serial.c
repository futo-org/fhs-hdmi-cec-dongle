#include "usb_serial.h"

#include "stm32f0xx.h"

#define NIBBLES_PER_WORD 8U

uint8_t usb_serial_number(uint16_t *out)
{
    static const char hex[] = "0123456789ABCDEF";
    const uint32_t *uid = (const uint32_t *)UID_BASE;

    for (uint8_t i = 0; i < USB_SERIAL_CHARS; i++) {
        uint32_t word = uid[i / NIBBLES_PER_WORD];
        uint8_t shift = (uint8_t)(28U - 4U * (i % NIBBLES_PER_WORD));

        out[i] = (uint16_t)hex[(word >> shift) & 0xFU];
    }
    return USB_SERIAL_CHARS;
}
