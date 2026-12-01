#include "app_image.h"
#include "boot_image.h"

#include "stm32f0xx.h"

#define THUMB_BIT 1UL

static const uint32_t *slot_base(image_slot_t slot)
{
    return slot == IMAGE_SLOT_BACKUP ? _backup_start : _app_start;
}

static uintptr_t slot_bytes(image_slot_t slot)
{
    if (slot == IMAGE_SLOT_BACKUP) {
        return (uintptr_t)_backup_end - (uintptr_t)_backup_start;
    }
    return (uintptr_t)_image_end - (uintptr_t)_app_start;
}

static uintptr_t header_offset(void)
{
    return (uintptr_t)&_app_header - (uintptr_t)_app_start;
}

static const app_image_header_t *header_of(image_slot_t slot)
{
    return (const app_image_header_t *)((uintptr_t)slot_base(slot) + header_offset());
}

static uintptr_t ram_end(void)
{
    return (uintptr_t)&_boot_request + sizeof(_boot_request);
}

static bool header_valid(image_slot_t slot)
{
    const app_image_header_t *header = header_of(slot);

    return header->magic == APP_IMAGE_MAGIC &&
           header->size % sizeof(uint32_t) == 0U &&
           header->size >= header_offset() + sizeof(*header) &&
           header->size <= slot_bytes(slot);
}

/* Both slots hold images linked for the application slot. */
static bool vectors_valid(image_slot_t slot, uint32_t size)
{
    const uint32_t *base = slot_base(slot);
    uintptr_t stack = base[0];
    uintptr_t reset = base[1];
    uintptr_t start = (uintptr_t)_app_start;

    return stack > SRAM_BASE && stack <= ram_end() &&
           (reset & THUMB_BIT) != 0U &&
           reset > start && reset < start + size;
}

/* The CRC unit with input and output bit-reversed gives zlib's CRC-32,
   which tools/image.py computes. */
static uint32_t image_crc(image_slot_t slot, uint32_t size)
{
    const uint32_t *base = slot_base(slot);
    const uint32_t *skip = &header_of(slot)->crc32;
    uint32_t words = size / sizeof(uint32_t);
    uint32_t crc;

    RCC->AHBENR |= RCC_AHBENR_CRCEN;
    CRC->CR = CRC_CR_REV_IN | CRC_CR_REV_OUT | CRC_CR_RESET;
    for (uint32_t i = 0; i < words; i++) {
        if (&base[i] != skip) {
            CRC->DR = base[i];
        }
    }
    crc = ~CRC->DR;
    RCC->AHBENR &= ~RCC_AHBENR_CRCEN;
    return crc;
}

bool image_valid(image_slot_t slot)
{
    const app_image_header_t *header = header_of(slot);

    return header_valid(slot) &&
           vectors_valid(slot, header->size) &&
           image_crc(slot, header->size) == header->crc32;
}

uint32_t image_size(image_slot_t slot)
{
    return header_of(slot)->size;
}

uint32_t image_crc32(image_slot_t slot)
{
    return header_of(slot)->crc32;
}

uint32_t app_image_end(void)
{
    if (!header_valid(IMAGE_SLOT_APP)) {
        return (uint32_t)(uintptr_t)_image_end;
    }
    return (uint32_t)((uintptr_t)_app_start + image_size(IMAGE_SLOT_APP));
}

void app_image_start(void)
{
    void (*reset)(void) = (void (*)(void))_app_start[1];

    __set_MSP(_app_start[0]);
    reset();
}
