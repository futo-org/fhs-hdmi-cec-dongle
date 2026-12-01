#ifndef BOOT_H
#define BOOT_H

#include <stdbool.h>
#include <stdint.h>

/* Starts of an unconfirmed image that reset without the watchdog firing,
   such as an image that keeps resetting itself, before it counts as failed. */
#define BOOT_MAX_TRIALS 3U

typedef struct {
    bool dfu_requested;
    bool watchdog_reset;
    bool app_valid;
    bool app_confirmed;
    bool app_fits_backup;
    bool backup_valid;
    bool backup_matches_app;
    bool state_full;
    uint32_t trials;
} boot_inputs_t;

typedef enum {
    BOOT_START_APP,         /* confirmed image */
    BOOT_TRY_APP,           /* unconfirmed image, one more trial */
    BOOT_RESTORE_BACKUP,    /* copy the backup over the application, then reset */
    BOOT_DFU_UNTIL_IDLE,    /* DFU, reset to the application once the host goes quiet */
    BOOT_DFU,               /* DFU until the host writes an image */
} boot_action_t;

boot_action_t boot_decide(const boot_inputs_t *in);

/* Copy the application to the backup slot before entering DFU, so a new
   image that fails can be undone. */
bool boot_should_back_up(const boot_inputs_t *in);

/* Clear a full boot state page down to the application's record, for
   images too large to back up, which never reach the compaction a backup
   does. */
bool boot_should_compact(const boot_inputs_t *in);

#endif
