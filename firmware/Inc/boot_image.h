/* What the bootloader and the application agree on. Addresses come from layout.ld. */
#ifndef BOOT_IMAGE_H
#define BOOT_IMAGE_H

#include <stdint.h>

#define APP_IMAGE_MAGIC     0x50414346UL    /* "FCAP" */
#define BOOT_REQUEST_DFU    0xDF00B007UL
#define BOOT_CONFIRM_MAGIC  0x4B4F4346UL    /* "FCOK" */
#define BOOT_ERASED_WORD    0xFFFFFFFFUL

/* tools/image.py fills in size and crc32 after linking. */
typedef struct {
    uint32_t magic;
    uint32_t size;      /* bytes from the start of the image, a multiple of 4 */
    uint32_t crc32;     /* zlib CRC-32 of the image, leaving this field out */
} app_image_header_t;

/* The application writes one into the boot state page once it has run with
   USB up. crc32 goes first, so a record torn by power loss never counts. */
typedef struct {
    uint32_t crc32;
    uint32_t magic;
} boot_confirm_t;

extern const uint32_t _app_start[];
extern const uint32_t _app_slot_end[];
extern const uint32_t _image_end[];
extern const app_image_header_t _app_header;
extern const uint32_t _backup_start[];
extern const uint32_t _backup_end[];
extern const boot_confirm_t _boot_state_page[];
extern const uint8_t _boot_state_page_size[];
extern uint32_t _ram_vectors[];
extern const uint8_t _ram_vectors_size[];
extern uint32_t _boot_trials;
extern uint32_t _boot_request;

#endif
