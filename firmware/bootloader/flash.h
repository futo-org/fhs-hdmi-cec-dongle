#ifndef FLASH_H
#define FLASH_H

#include <stdint.h>

#define FLASH_PAGE_BYTES 2048U

typedef enum {
    FLASH_OK,
    FLASH_ERR_ERASE,
    FLASH_ERR_PROGRAM,
    FLASH_ERR_VERIFY,
} flash_result_t;

/* Erases the page at page_addr, then writes len bytes from data to its start. */
flash_result_t flash_write_page(uint32_t page_addr, const uint8_t *data, uint16_t len);

#endif
