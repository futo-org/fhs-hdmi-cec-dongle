#include "flash.h"

#include "stm32f0xx.h"

#include <string.h>

#define ERASED_BYTE  0xFFU
#define FLASH_ERRORS (FLASH_SR_PGERR | FLASH_SR_WRPRTERR)

static void unlock(void)
{
    if ((FLASH->CR & FLASH_CR_LOCK) != 0U) {
        FLASH->KEYR = FLASH_KEY1;
        FLASH->KEYR = FLASH_KEY2;
    }
}

static void lock(void)
{
    FLASH->CR |= FLASH_CR_LOCK;
}

static uint32_t wait_done(void)
{
    uint32_t status;

    while ((FLASH->SR & FLASH_SR_BSY) != 0U) {
    }
    status = FLASH->SR;
    FLASH->SR = FLASH_SR_EOP | FLASH_ERRORS;
    return status & FLASH_ERRORS;
}

static flash_result_t erase(uint32_t page_addr)
{
    uint32_t errors;

    FLASH->CR |= FLASH_CR_PER;
    FLASH->AR = page_addr;
    FLASH->CR |= FLASH_CR_STRT;
    errors = wait_done();
    FLASH->CR &= ~FLASH_CR_PER;
    return errors == 0U ? FLASH_OK : FLASH_ERR_ERASE;
}

static flash_result_t program(uint32_t addr, const uint8_t *data, uint16_t len)
{
    volatile uint16_t *dst = (volatile uint16_t *)addr;
    uint32_t errors = 0;

    FLASH->CR |= FLASH_CR_PG;
    for (uint16_t i = 0; i < len && errors == 0U; i += 2U) {
        uint8_t high = (uint16_t)(i + 1U) < len ? data[i + 1U] : ERASED_BYTE;

        dst[i / 2U] = (uint16_t)(data[i] | (high << 8));
        errors = wait_done();
    }
    FLASH->CR &= ~FLASH_CR_PG;
    return errors == 0U ? FLASH_OK : FLASH_ERR_PROGRAM;
}

flash_result_t flash_write_page(uint32_t page_addr, const uint8_t *data, uint16_t len)
{
    flash_result_t result;

    unlock();
    result = erase(page_addr);
    if (result == FLASH_OK) {
        result = program(page_addr, data, len);
    }
    lock();

    if (result == FLASH_OK && memcmp((const void *)page_addr, data, len) != 0) {
        result = FLASH_ERR_VERIFY;
    }
    return result;
}
