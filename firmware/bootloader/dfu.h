#ifndef DFU_H
#define DFU_H

#include <stdint.h>

/* Milliseconds since the host last downloaded, uploaded or manifested. */
uint32_t dfu_idle_ms(void);

#endif
