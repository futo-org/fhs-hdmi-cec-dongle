#include "dfu.h"
#include "app_image.h"
#include "boot_image.h"
#include "flash.h"
#include "usb_serial.h"

#include "fhs-cec-proto.h"
#include "stm32f0xx.h"
#include "tusb.h"

#include <string.h>

#define BOOTLOADER_BCD_DEVICE 0x0000U   /* fwupd reads 0.0.0, so any release is an upgrade */
#define DFU_DETACH_TIMEOUT_MS 1000U
#define DNBUSY_POLL_MS        100U      /* a page erase plus 1024 halfword writes */
#define MANIFEST_POLL_MS      20U
#define MAX_POWER_MA          100U
#define STRING_MAX_CHARS      32U
#define DFU_ATTRIBUTES        (DFU_ATTR_CAN_DOWNLOAD | DFU_ATTR_CAN_UPLOAD | \
                               DFU_ATTR_MANIFESTATION_TOLERANT | DFU_ATTR_WILL_DETACH)

_Static_assert(CFG_TUD_DFU_XFER_BUFSIZE == FLASH_PAGE_BYTES, "a DFU block must be one flash page");

enum {
    ITF_NUM_DFU,
    ITF_NUM_TOTAL
};

enum {
    STRID_LANGID,
    STRID_MANUFACTURER,
    STRID_PRODUCT,
    STRID_SERIAL,
    STRID_DFU,
};

#define CONFIG_TOTAL_LEN (TUD_CONFIG_DESC_LEN + TUD_DFU_DESC_LEN(1))

static const tusb_desc_device_t device_desc = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = 0x00,
    .bDeviceSubClass = 0x00,
    .bDeviceProtocol = 0x00,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = FHS_CEC_USB_VID,
    .idProduct = FHS_CEC_USB_PID,
    .bcdDevice = BOOTLOADER_BCD_DEVICE,
    .iManufacturer = STRID_MANUFACTURER,
    .iProduct = STRID_PRODUCT,
    .iSerialNumber = STRID_SERIAL,
    .bNumConfigurations = 1,
};

static const uint8_t config_desc[] = {
    TUD_CONFIG_DESCRIPTOR(1, ITF_NUM_TOTAL, 0, CONFIG_TOTAL_LEN, 0x00, MAX_POWER_MA),
    TUD_DFU_DESCRIPTOR(ITF_NUM_DFU, 1, STRID_DFU, DFU_ATTRIBUTES, DFU_DETACH_TIMEOUT_MS,
                       CFG_TUD_DFU_XFER_BUFSIZE),
};

_Static_assert(sizeof(config_desc) == CONFIG_TOTAL_LEN, "configuration length");

static const char *const strings[] = {
    [STRID_MANUFACTURER] = "FUTO",
    [STRID_PRODUCT] = "FHS CEC Adapter",
    [STRID_DFU] = "FHS CEC application",
};

uint8_t const *tud_descriptor_device_cb(void)
{
    return (uint8_t const *)&device_desc;
}

uint8_t const *tud_descriptor_configuration_cb(uint8_t index)
{
    (void)index;
    return config_desc;
}

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    static uint16_t desc[1 + STRING_MAX_CHARS];
    uint8_t chars;

    (void)langid;

    if (index == STRID_LANGID) {
        desc[1] = 0x0409;           /* English (US) */
        chars = 1;
    } else if (index == STRID_SERIAL) {
        chars = usb_serial_number(&desc[1]);
    } else if (index < TU_ARRAY_SIZE(strings) && strings[index] != NULL) {
        const char *s = strings[index];

        chars = (uint8_t)strlen(s);
        for (uint8_t i = 0; i < chars; i++) {
            desc[1 + i] = (uint16_t)s[i];
        }
    } else {
        return NULL;
    }

    desc[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2U * chars + 2U));
    return desc;
}

static uint32_t block_addr(uint16_t block_num)
{
    return (uint32_t)_app_start + (uint32_t)block_num * CFG_TUD_DFU_XFER_BUFSIZE;
}

static uint8_t dfu_status(flash_result_t result)
{
    switch (result) {
    case FLASH_OK:
        return DFU_STATUS_OK;
    case FLASH_ERR_ERASE:
        return DFU_STATUS_ERR_ERASE;
    case FLASH_ERR_PROGRAM:
        return DFU_STATUS_ERR_PROG;
    default:
        return DFU_STATUS_ERR_VERIFY;
    }
}

static uint32_t last_activity_ms;

static void note_activity(void)
{
    last_activity_ms = tusb_time_millis_api();
}

uint32_t dfu_idle_ms(void)
{
    return tusb_time_millis_api() - last_activity_ms;
}

uint32_t tud_dfu_get_timeout_cb(uint8_t alt, uint8_t state)
{
    (void)alt;
    return state == DFU_DNBUSY ? DNBUSY_POLL_MS : MANIFEST_POLL_MS;
}

void tud_dfu_download_cb(uint8_t alt, uint16_t block_num, uint8_t const *data, uint16_t length)
{
    uint32_t addr = block_addr(block_num);

    (void)alt;
    note_activity();

    if (addr + length > (uint32_t)(uintptr_t)_image_end) {
        tud_dfu_finish_flashing(DFU_STATUS_ERR_ADDRESS);
        return;
    }
    tud_dfu_finish_flashing(dfu_status(flash_write_page(addr, data, length)));
}

void tud_dfu_manifest_cb(uint8_t alt)
{
    (void)alt;
    note_activity();
    tud_dfu_finish_flashing(image_valid(IMAGE_SLOT_APP) ? DFU_STATUS_OK : DFU_STATUS_ERR_FIRMWARE);
}

uint16_t tud_dfu_upload_cb(uint8_t alt, uint16_t block_num, uint8_t *data, uint16_t length)
{
    uint32_t addr = block_addr(block_num);
    uint32_t end = app_image_end();
    uint16_t count;

    (void)alt;
    note_activity();

    if (addr >= end) {
        return 0;
    }
    count = (uint16_t)TU_MIN((uint32_t)length, end - addr);
    memcpy(data, (const void *)addr, count);
    return count;
}

void tud_dfu_detach_cb(void)
{
    NVIC_SystemReset();
}
