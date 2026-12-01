#ifndef ROLLBACK_H
#define ROLLBACK_H

#include <stdbool.h>

/* Rewrites the boot state page with only the confirmed application's record. */
bool rollback_compact_state(void);

/* Copies the confirmed application to the backup slot, then compacts the
   boot state page. */
bool rollback_back_up(void);

/* Copies the backup over the application slot. */
bool rollback_restore(void);

#endif
