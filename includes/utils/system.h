#ifndef UTILS_SYSTEM_H
#define UTILS_SYSTEM_H

#include "pico/stdlib.h"
#include "hardware/watchdog.h"

void system_init();

void reboot();

#endif // UTILS_SYSTEM_H