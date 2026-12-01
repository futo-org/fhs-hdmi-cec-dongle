#include "boot.h"

static bool can_restore(const boot_inputs_t *in)
{
    return in->backup_valid && !in->backup_matches_app;
}

bool boot_should_back_up(const boot_inputs_t *in)
{
    return in->dfu_requested && in->app_valid && in->app_confirmed &&
           in->app_fits_backup && !in->backup_matches_app;
}

bool boot_should_compact(const boot_inputs_t *in)
{
    return in->dfu_requested && in->app_valid && in->app_confirmed && in->state_full &&
           !boot_should_back_up(in);
}

boot_action_t boot_decide(const boot_inputs_t *in)
{
    if (in->dfu_requested) {
        return BOOT_DFU_UNTIL_IDLE;
    }
    if (!in->app_valid) {
        return can_restore(in) ? BOOT_RESTORE_BACKUP : BOOT_DFU;
    }
    if (in->app_confirmed) {
        return in->watchdog_reset ? BOOT_DFU_UNTIL_IDLE : BOOT_START_APP;
    }
    if (in->watchdog_reset || in->trials >= BOOT_MAX_TRIALS) {
        return can_restore(in) ? BOOT_RESTORE_BACKUP : BOOT_DFU;
    }
    return BOOT_TRY_APP;
}
