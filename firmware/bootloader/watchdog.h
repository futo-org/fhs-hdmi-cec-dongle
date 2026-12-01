#ifndef WATCHDOG_H
#define WATCHDOG_H

/* Starts the independent watchdog, about 13 s, which only a reset stops.
   The application keeps it fed; if it stops, the next boot sees why. */
void watchdog_start(void);

#endif
