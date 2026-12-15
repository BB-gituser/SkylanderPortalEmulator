#ifndef USB_H
#define USB_H

#include "pico/mutex.h"
#include "pico/multicore.h"

#include <stdbool.h>

#include "utils/queue.h"


typedef struct {
    int slotId;
    int action;
} updateSlot;

extern queue   *threadQueue;
extern mutex_t  mutex;

void core1_thread(void);

#endif // USB_H