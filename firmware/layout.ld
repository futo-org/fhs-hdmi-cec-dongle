/* Flash and RAM layout shared by the bootloader and the application. */

MEMORY
{
  BOOT         (rx)  : ORIGIN = 0x08000000, LENGTH = 12K
  APP          (rx)  : ORIGIN = 0x08003000, LENGTH = 56K
  BACKUP       (r)   : ORIGIN = 0x08011000, LENGTH = 56K
  BOOT_STATE   (r)   : ORIGIN = 0x0801F000, LENGTH = 2K
  SETTINGS     (r)   : ORIGIN = 0x0801F800, LENGTH = 2K
  IMAGE        (rx)  : ORIGIN = 0x08003000, LENGTH = 112K
  RAM_VECTORS  (xrw) : ORIGIN = 0x20000000, LENGTH = 0xC0
  RAM          (xrw) : ORIGIN = 0x200000C0, LENGTH = 16K - 0xC0 - 8
  BOOT_TRIALS  (rw)  : ORIGIN = 0x20003FF8, LENGTH = 4
  BOOT_REQUEST (rw)  : ORIGIN = 0x20003FFC, LENGTH = 4
}

_app_start = ORIGIN(APP);
_app_slot_end = ORIGIN(APP) + LENGTH(APP);
_app_header = ORIGIN(APP) + LENGTH(RAM_VECTORS);
_image_end = ORIGIN(IMAGE) + LENGTH(IMAGE);

_backup_start = ORIGIN(BACKUP);
_backup_end = ORIGIN(BACKUP) + LENGTH(BACKUP);

_boot_state_page = ORIGIN(BOOT_STATE);
_boot_state_page_size = LENGTH(BOOT_STATE);

_ram_vectors = ORIGIN(RAM_VECTORS);
_ram_vectors_size = LENGTH(RAM_VECTORS);
_boot_trials = ORIGIN(BOOT_TRIALS);
_boot_request = ORIGIN(BOOT_REQUEST);

_settings_page = ORIGIN(SETTINGS);
_settings_page_size = LENGTH(SETTINGS);

_estack = ORIGIN(RAM) + LENGTH(RAM);

ASSERT(ORIGIN(BACKUP) == _app_slot_end && LENGTH(BACKUP) == LENGTH(APP), "BACKUP must follow APP and match its size")
ASSERT(ORIGIN(IMAGE) == ORIGIN(APP) && _image_end == _backup_end, "IMAGE must cover APP and BACKUP")
ASSERT(ORIGIN(BOOT_STATE) == _backup_end && ORIGIN(SETTINGS) == ORIGIN(BOOT_STATE) + LENGTH(BOOT_STATE), "flash pages out of order")
